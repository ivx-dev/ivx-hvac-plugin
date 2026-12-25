#pragma once
// The simulated car behind a real Databroker, for the build machine: starts the program given, on a free port of this machine,
// without tokens, reports the car's signals to it and carries out what it hands on.
#include "sim.h"

#include <ostream>

#include <string>

namespace vehicle {

// The catalogue of these signals alone, as the Databroker reads one.
void catalogue(std::ostream& out, const std::vector<Row>& rows);

class KuksaCar {
public:
    KuksaCar(std::shared_ptr<SimCar> car, std::string program);
    ~KuksaCar();
    std::string address() const { return "127.0.0.1:" + std::to_string(port_); }
    std::string token() const { return folder_ + "/token"; }    // a file: the Databroker wants none here, the Broker does to set
    // The Databroker answers nothing, or goes on. (Another one cannot begin at once: 0.7.1 does not reuse a port.)
    void hang(bool is);

private:
    void start();
    struct Impl;
    std::shared_ptr<SimCar> car_;
    std::string program_, folder_;
    int port_ = 0, pid_ = 0;
    std::unique_ptr<Impl> impl_;
};

}  // namespace vehicle
