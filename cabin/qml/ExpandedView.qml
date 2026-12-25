import QtQuick
import CabinScene

// The Cabin plugin expanded: how the two seats stand, and which part of them moves. One seat below two thirds of the screen.
SeatView {
    driver: LiveSeat {}
    passenger: LiveSeat {}
    driverRight: CabinReport.driverRight
}
