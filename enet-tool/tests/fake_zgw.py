"""Test-Gegenstelle: simuliert ein BMW-Gateway (HSFZ) auf 127.0.0.1, damit bmw_enet.py ohne Auto getestet werden kann.
Sendet zu jeder Anfrage zuerst eine Quittung (Steuerwort 0x0002, Echo), dann die Antwort.
Nur zum Testen am PC – die Werte sind erfunden."""
import socket
import struct
import threading

VIN = b"WBA1S510005A12345"
DIDS = {(0x12, 0xF190): VIN, (0x10, 0xF190): VIN, (0x12, 0x4000): bytes([0x12, 0x34]), (0x12, 0x4005): bytes([0x00, 0xC8])}
ECUS = {0x10, 0x12, 0x29, 0x60}


def handle(conn):
    def send(ctrl, payload):
        conn.sendall(struct.pack(">IH", len(payload), ctrl) + payload)
    try:
        while True:
            hdr = conn.recv(6, socket.MSG_WAITALL)
            if len(hdr) < 6:
                return
            n, ctrl = struct.unpack(">IH", hdr)
            data = conn.recv(n, socket.MSG_WAITALL)
            src, dst, uds = data[0], data[1], data[2:]
            send(0x0002, data)                                   # Quittung / Echo
            if dst not in ECUS:
                send(0x0043, b"")
                continue
            if uds[0] == 0x3E:
                resp = bytes([0x7E, 0x00])
            elif uds[0] == 0x22:
                did = uds[1] << 8 | uds[2]
                if (dst, did) in DIDS:
                    if did == 0x4005:                            # einmal "Antwort folgt" testen
                        send(0x0001, bytes([dst, src, 0x7F, 0x22, 0x78]))
                    resp = bytes([0x62, uds[1], uds[2]]) + DIDS[(dst, did)]
                else:
                    resp = bytes([0x7F, 0x22, 0x31])
            elif uds[0] == 0x19:
                resp = bytes([0x59, 0x02, 0xFF, 0x48, 0x05, 0x01, 0x09, 0x2A, 0x82, 0x10, 0x08])
            else:
                resp = bytes([0x7F, uds[0], 0x11])
            send(0x0001, bytes([dst, src]) + resp)
    finally:
        conn.close()


def udp():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.bind(("127.0.0.1", 6811))
    while True:
        data, addr = s.recvfrom(64)
        if data == struct.pack(">IH", 0, 0x11):
            txt = b"DIAGADR10BMWMAC001A37B44210BMWVIN" + VIN
            s.sendto(struct.pack(">IH", len(txt), 0x11) + txt, addr)


def main():
    threading.Thread(target=udp, daemon=True).start()
    srv = socket.socket()
    srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    srv.bind(("127.0.0.1", 6801))
    srv.listen()
    while True:
        c, _ = srv.accept()
        threading.Thread(target=handle, args=(c,), daemon=True).start()


if __name__ == "__main__":
    main()
