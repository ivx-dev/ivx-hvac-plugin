#include "kuksa_car.h"

#include "kuksa/val/v2/val.grpc.pb.h"

#include <grpcpp/grpcpp.h>

#include <atomic>
#include <csignal>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <map>
#include <netinet/in.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <thread>
#include <fcntl.h>
#include <unistd.h>

namespace vehicle {

namespace kuksa = ::kuksa::val::v2;
using namespace std::chrono_literals;

namespace {

const char* type(const Row& row) {
    switch (row.kind) {
        case Kind::Float: return "float";
        case Kind::Switch: return "boolean";
        case Kind::Whole: return row.low < 0 ? "int8" : row.high > 255 ? "uint16" : "uint8";
        default: return "string";
    }
}

// The catalogue: the car's own signals, no others.
struct Branch { std::map<std::string, Branch> children; const Row* row = nullptr; };
void write(std::ostream& out, const std::map<std::string, Branch>& all) {
    out << '{';
    for (const char* comma = ""; const auto& [name, one] : all) {
        out << comma << '"' << name << "\":{\"description\":\"\",\"uuid\":\"\",\"type\":\"" << (!one.row ? "branch" : one.row->settable ? "actuator" : "sensor") << '"';
        if (one.row) {
            out << ",\"datatype\":\"" << type(*one.row) << '"';
            if (one.row->kind == Kind::Word) {
                out << ",\"allowed\":[";
                for (size_t i = 0; i < one.row->words.size(); ++i) out << (i ? "," : "") << '"' << one.row->words[i] << '"';
                out << ']';
            }
        } else {
            out << ",\"children\":";
            write(out, one.children);
        }
        out << '}';
        comma = ",";
    }
    out << '}';
}

void fill(kuksa::Value& v, const Row& row, const Reading& is) {
    switch (row.kind) {
        case Kind::Float: return v.set_float_(is.value);
        case Kind::Switch: return v.set_bool_(is.value != 0);
        case Kind::Whole: return row.low < 0 ? v.set_int32(int32_t(is.value)) : v.set_uint32(uint32_t(is.value));
        case Kind::Word: return v.set_string(std::string(row.words[size_t(is.value)]));
        case Kind::List: return v.set_string(is.list.at(0));
    }
}
std::optional<float> number(const kuksa::Value& v, const Row& row) {
    switch (v.typed_value_case()) {
        case kuksa::Value::kFloat: return v.float_();
        case kuksa::Value::kBool: return float(v.bool_());
        case kuksa::Value::kUint32: return float(v.uint32());
        case kuksa::Value::kInt32: return float(v.int32());
        default: break;
    }
    const auto word = std::ranges::find(row.words, v.string());
    return word != row.words.end() ? std::optional(float(word - row.words.begin())) : std::nullopt;
}

int free_port() {
    const int s = ::socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in at{};
    at.sin_family = AF_INET;
    at.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    socklen_t size = sizeof at;
    ::bind(s, reinterpret_cast<sockaddr*>(&at), size);
    ::getsockname(s, reinterpret_cast<sockaddr*>(&at), &size);
    ::close(s);
    return ntohs(at.sin_port);
}

}  // namespace

struct KuksaCar::Impl {
    using Stream = grpc::ClientReaderWriter<kuksa::OpenProviderStreamRequest, kuksa::OpenProviderStreamResponse>;
    std::shared_ptr<SimCar> car;
    std::unique_ptr<kuksa::VAL::Stub> stub;
    std::atomic<bool> stopping = false;
    std::thread reporter;

    // Whoever carries out: while it is open, the Databroker hands on what is asked.
    struct Carrier {
        grpc::ClientContext context;
        std::unique_ptr<Stream> stream;
        std::thread thread;
        std::atomic<bool> over = false;
        ~Carrier() {
            context.TryCancel();
            if (thread.joinable()) thread.join();
            if (stream) stream->Finish();
        }
    };
    std::unique_ptr<Carrier> carrier;

    Impl(std::shared_ptr<SimCar> c, const std::string& address) : car(std::move(c)), stub(kuksa::VAL::NewStub(grpc::CreateChannel(address, grpc::InsecureChannelCredentials()))) {
        reporter = std::thread([this] { run(); });
    }
    ~Impl() {
        stopping = true;
        reporter.join();
        carrier.reset();
    }

    void open() {
        auto one = std::make_unique<Carrier>();
        std::map<int32_t, size_t> ids;
        kuksa::OpenProviderStreamRequest claim;
        for (size_t i = 0; i < car->size(); ++i) {
            if (!car->row(i).settable) continue;
            grpc::ClientContext context;
            kuksa::ListMetadataRequest what;
            what.set_root(std::string(car->row(i).path));
            kuksa::ListMetadataResponse is;
            if (!stub->ListMetadata(&context, what, &is).ok() || !is.metadata_size()) return;
            ids[is.metadata(0).id()] = i;
            claim.mutable_provide_actuation_request()->add_actuator_identifiers()->set_path(what.root());
        }
        one->stream = stub->OpenProviderStream(&one->context);
        kuksa::OpenProviderStreamResponse answer;
        if (!one->stream->Write(claim) || !one->stream->Read(&answer) || !answer.has_provide_actuation_response()) return;
        one->thread = std::thread([this, ids, one = one.get()] {
            for (kuksa::OpenProviderStreamResponse m; one->stream->Read(&m);)
                for (const auto& asked : m.batch_actuate_stream_request().actuate_requests()) {
                    const auto id = ids.find(asked.signal_id().id());
                    if (id == ids.end()) continue;
                    if (const auto value = number(asked.value(), car->row(id->second))) car->ask(id->second, *value, std::chrono::steady_clock::now());
                }
            one->over = true;
        });
        carrier = std::move(one);
    }

    bool publish(size_t i, const std::optional<Reading>& is) {
        grpc::ClientContext context;
        context.set_deadline(std::chrono::system_clock::now() + 500ms);
        kuksa::PublishValueRequest request;
        request.mutable_signal_id()->set_path(std::string(car->row(i).path));
        request.mutable_data_point();   // empty: it is not known
        if (is) fill(*request.mutable_data_point()->mutable_value(), car->row(i), *is);
        kuksa::PublishValueResponse response;
        return stub->PublishValue(&context, request, &response).ok();
    }

    void run() {    // what changed at once, the rest once a second
        struct Last { std::optional<Reading> is; std::chrono::steady_clock::time_point at{}; };
        std::vector<Last> last(car->size());
        for (; !stopping; std::this_thread::sleep_for(50ms)) {
            const auto ways = car->ways();
            if (carrier && (carrier->over || ways == SimCar::Ways::Refuses || ways == SimCar::Ways::Away)) carrier.reset();
            if (!carrier && ways != SimCar::Ways::Refuses && ways != SimCar::Ways::Away) open();
            const auto now = std::chrono::steady_clock::now();
            for (size_t i = 0; i < last.size() && !stopping; ++i) {
                const auto is = car->at(i);
                const bool same = is.has_value() == last[i].is.has_value() && (!is || (is->value == last[i].is->value && is->list == last[i].is->list));
                if (same && now - last[i].at < 1s) continue;
                if (publish(i, is)) last[i] = {is, now};
                else break;     // no Databroker yet, or no longer
            }
        }
    }
};

void catalogue(std::ostream& out, const std::vector<Row>& rows) {
    std::map<std::string, Branch> all;
    for (const auto& row : rows) {
        auto* level = &all;
        Branch* at = nullptr;
        std::string part;
        for (std::istringstream path{std::string(row.path)}; std::getline(path, part, '.'); level = &at->children) at = &(*level)[part];
        if (!at->row || row.settable) at->row = &row;       // two plugins may have it, and one of them set it
    }
    write(out, all);
}

KuksaCar::KuksaCar(std::shared_ptr<SimCar> car, std::string program) : car_(std::move(car)), program_(std::move(program)), port_(free_port()) {
    char name[] = "/tmp/hvac-car-XXXXXX";
    folder_ = ::mkdtemp(name) ? name : "/tmp";
    std::ofstream(token()) << "none\n";
    std::vector<Row> rows;
    for (size_t i = 0; i < car_->size(); ++i) rows.push_back(car_->row(i));
    { std::ofstream file(folder_ + "/vss.json"); catalogue(file, rows); }
    start();
}
KuksaCar::~KuksaCar() {
    impl_.reset();
    if (pid_ > 0) ::kill(pid_, SIGKILL), ::waitpid(pid_, nullptr, 0);
    std::error_code none;
    std::filesystem::remove_all(folder_, none);
}
void KuksaCar::start() {
    const std::string vss = folder_ + "/vss.json", log = folder_ + "/log", port = std::to_string(port_);
    pid_ = ::fork();
    if (!pid_) {
        ::prctl(PR_SET_PDEATHSIG, SIGKILL);
        const int out = ::open(log.c_str(), O_CREAT | O_WRONLY | O_APPEND, 0600);
        ::dup2(out, 1), ::dup2(out, 2);
        ::execl(program_.c_str(), program_.c_str(), "--address", "127.0.0.1", "--port", port.c_str(), "--vss", vss.c_str(), "--insecure", "--disable-authorization", nullptr);
        std::_Exit(127);
    }
    impl_ = std::make_unique<Impl>(car_, address());
}
void KuksaCar::hang(bool is) { ::kill(pid_, is ? SIGSTOP : SIGCONT); }

}  // namespace vehicle
