
import json

from electrolab.serial_reader import NanoSerialReader


class FakeSerial:
    """Simulate a serial port for automated testing."""

    def __init__(self, lines):
        self.lines = iter(lines)
        self.closed = False

    def readline(self):
        return next(self.lines, b"")

    def close(self):
        self.closed = True


def mock_packet(seq, uptime_ms):
    return (
        json.dumps({
            "version": 1,
            "kind": "sample",
            "seq": seq,
            "uptime_ms": uptime_ms,
            "bus_voltage_v": 4.0,
            "shunt_voltage_mv": 45.0,
            "current_ma": 450.0,
            "source": "ARDUINO_MOCK",
            "simulated": True,
        }) + "\n"
    ).encode("utf-8")


def test_consecutive_packets():
    fake = FakeSerial([
        mock_packet(0, 500),
        mock_packet(1, 1000),
    ])

    reader = NanoSerialReader(connection=fake)

    first = reader.read_event()
    second = reader.read_event()

    assert first.status == "sample"
    assert first.continuous is False

    assert second.status == "sample"
    assert second.continuous is True


def test_missing_packet_breaks_continuity():
    fake = FakeSerial([
        mock_packet(0, 500),
        mock_packet(3, 2000),
    ])

    reader = NanoSerialReader(connection=fake)

    reader.read_event()
    second = reader.read_event()

    assert second.status == "sample"
    assert second.continuous is False


def test_invalid_packet():
    fake = FakeSerial([b"not valid json\n"])

    reader = NanoSerialReader(connection=fake)

    event = reader.read_event()

    assert event.status == "invalid"


def test_timeout_breaks_continuity():
    fake = FakeSerial([
        mock_packet(0, 500),
        b"",
        mock_packet(1, 1000),
    ])

    reader = NanoSerialReader(connection=fake)

    reader.read_event()
    timeout = reader.read_event()
    resumed = reader.read_event()

    assert timeout.status == "timeout"
    assert resumed.continuous is False



def test_recovery_after_timeout():
    fake = FakeSerial([
        b"",
        mock_packet(0, 500),
        mock_packet(1, 1000),
    ])

    reader = NanoSerialReader(connection=fake)

    timeout = reader.read_event()
    first = reader.read_event()
    second = reader.read_event()

    assert timeout.status == "timeout"

    assert first.status == "sample"
    assert first.continuous is False

    assert second.status == "sample"
    assert second.continuous is True



def test_untrusted_packet_rejected():
    packet = json.loads(
        mock_packet(0, 500).decode("utf-8")
    )

    packet["simulated"] = False

    fake = FakeSerial([
        (json.dumps(packet) + "\n").encode("utf-8")
    ])

    reader = NanoSerialReader(connection=fake)
    event = reader.read_event()

    assert event.status == "invalid"




def live_packet(seq, uptime_ms):
    packet = json.loads(
        mock_packet(seq, uptime_ms).decode("utf-8")
    )

    packet["source"] = "ARDUINO_LIVE"
    packet["simulated"] = False

    return (json.dumps(packet) + "\n").encode("utf-8")


def test_live_packets_are_accepted_in_live_mode():
    fake = FakeSerial([
        live_packet(0, 500),
        live_packet(1, 1000),
    ])

    reader = NanoSerialReader(
        connection=fake,
        expected_source="ARDUINO_LIVE",
    )

    first = reader.read_event()
    second = reader.read_event()

    assert first.status == "sample"
    assert first.continuous is False
    assert second.status == "sample"
    assert second.continuous is True


def test_mock_mode_rejects_live_packet():
    reader = NanoSerialReader(
        connection=FakeSerial([live_packet(0, 500)])
    )

    assert reader.read_event().status == "invalid"


def test_live_mode_rejects_mock_packet():
    reader = NanoSerialReader(
        connection=FakeSerial([mock_packet(0, 500)]),
        expected_source="ARDUINO_LIVE",
    )

    assert reader.read_event().status == "invalid"


def test_live_mode_rejects_incorrect_simulation_flag():
    packet = json.loads(
        live_packet(0, 500).decode("utf-8")
    )
    packet["simulated"] = True

    fake = FakeSerial([
        (json.dumps(packet) + "\n").encode("utf-8")
    ])

    reader = NanoSerialReader(
        connection=fake,
        expected_source="ARDUINO_LIVE",
    )

    assert reader.read_event().status == "invalid"




