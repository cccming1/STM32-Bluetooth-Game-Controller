#!/usr/bin/env python3
"""Mac BLE UART terminal for the ATK-BLE02. Does not create a /dev/cu.* port."""
import argparse
import asyncio
import sys

SERVICE = '9ecadc24-0ee5-a9e0-93f3-a3b50100406e'
NOTIFY = '9ecadc24-0ee5-a9e0-93f3-a3b50300406e'
WRITE = '9ecadc24-0ee5-a9e0-93f3-a3b50200406e'

class Lines:
    def __init__(self): self.pending = bytearray()
    def feed(self, data):
        self.pending.extend(data)
        result = []
        while b'\n' in self.pending:
            line, _, rest = self.pending.partition(b'\n')
            self.pending = bytearray(rest)
            text = line.rstrip(b'\r').decode('utf-8', errors='backslashreplace')
            # Don't send received terminal escape/control bytes to the shell UI.
            result.append(''.join(c if c.isprintable() or c == '\t' else repr(c)[1:-1] for c in text))
        if len(self.pending) > 4096:
            result.append('[unframed bytes] ' + self.pending.hex(' '))
            self.pending.clear()
        return result

def self_test():
    stream = Lines()
    assert stream.feed(b'PO') == []
    assert stream.feed(b'NG\r\n') == ['PONG']
    assert stream.feed(b'\xe2\x82') == []
    assert stream.feed(b'\xac\n') == ['€']
    assert '\x1b' not in stream.feed(b'\x1b[31mtest\n')[0]
    print('PASS: split notifications, UTF-8 assembly and terminal-control escaping')

async def run():
    try:
        from bleak import BleakScanner, BleakClient
    except ImportError:
        raise RuntimeError('Missing bleak. Please launch with launch_ble_terminal.command.')
    print('Scanning BLE devices for 8 seconds…')
    found = await BleakScanner.discover(timeout=8, return_adv=True)
    devices = sorted(found.values(), key=lambda pair: (
        SERVICE not in [u.lower() for u in pair[1].service_uuids],
        -(pair[1].rssi or -100)))
    if not devices:
        raise RuntimeError('No BLE devices found. Check Bluetooth permission and module power.')
    for i, (device, adv) in enumerate(devices, 1):
        candidate = ' [ATK-BLE02 service]' if SERVICE in [u.lower() for u in adv.service_uuids] else ''
        print(f'{i:2}. {adv.local_name or device.name or "(unnamed)"}  RSSI={adv.rssi}{candidate}')
    # No BLE connection exists while waiting for user selection.
    selection = input('Choose module number (check by proximity/power cycling): ').strip()
    if not selection.isdigit() or not 1 <= int(selection) <= len(devices):
        raise RuntimeError('Invalid selection; run again to rescan.')
    device = devices[int(selection)-1][0]
    disconnected = asyncio.Event()
    loop = asyncio.get_running_loop()
    def lost(_client): loop.call_soon_threadsafe(disconnected.set)
    print(f'Connecting to {device.name or device.address}…')
    async with BleakClient(device, disconnected_callback=lost, timeout=20) as client:
        service = client.services.get_service(SERVICE)
        if service is None:
            print('Discovered services:', ', '.join(s.uuid for s in client.services))
            raise RuntimeError('Expected MW579D service not found. No writes performed.')
        rx = service.get_characteristic(WRITE)
        tx = service.get_characteristic(NOTIFY)
        if rx is None or tx is None:
            for char in service.characteristics: print(char.uuid, char.properties)
            raise RuntimeError('Expected UART characteristics not found. No writes performed.')
        if not any(p in tx.properties for p in ('notify', 'indicate')):
            raise RuntimeError('Module TX does not support notifications/indications.')
        response = 'write' in rx.properties
        if not response and 'write-without-response' not in rx.properties:
            raise RuntimeError('Module RX is not writable.')
        lines = Lines()
        def received(_sender, data):
            for line in lines.feed(data): print('\n[RX] ' + line, flush=True)
        await client.start_notify(tx, received)
        print('CONNECTED; notifications subscribed.')
        print('Enter HI and press Return; expect [RX] PONG.')
        print('Each line gets CRLF. /quit exits. Firmware STABLE8-R3: STATUS, EVENT, STREAM, STOP.')
        queue = asyncio.Queue()
        def stdin_ready():
            line = sys.stdin.readline()
            queue.put_nowait(line if line else None)
        try:
            loop.add_reader(sys.stdin.fileno(), stdin_ready)
        except (OSError, PermissionError, NotImplementedError) as error:
            raise RuntimeError('Run in macOS Terminal, not an IDE output-only Console.') from error
        try:
            while client.is_connected:
                get_line = asyncio.create_task(queue.get())
                link_lost = asyncio.create_task(disconnected.wait())
                done, _ = await asyncio.wait((get_line, link_lost), return_when=asyncio.FIRST_COMPLETED)
                if link_lost in done:
                    get_line.cancel()
                    await asyncio.gather(get_line, return_exceptions=True)
                    print('DISCONNECTED. Run again to reconnect and resubscribe.')
                    break
                link_lost.cancel()
                await asyncio.gather(link_lost, return_exceptions=True)
                line = get_line.result()
                if line is None or line.strip() == '/quit': break
                text = line.rstrip('\r\n')
                if not text: continue
                payload = (text + '\r\n').encode('utf-8')
                if len(payload) > 162:
                    print('Please keep test lines within 160 UTF-8 bytes.'); continue
                for offset in range(0, len(payload), 20):
                    await client.write_gatt_char(rx, payload[offset:offset+20], response=response)
                    if not response: await asyncio.sleep(0.02)
                print('[TX / GATT submitted] ' + text)
        finally:
            loop.remove_reader(sys.stdin.fileno())
            if client.is_connected: await client.stop_notify(tx)
    print('Closed.')

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--self-test', action='store_true')
    args = parser.parse_args()
    if args.self_test: self_test(); return
    try: asyncio.run(run())
    except KeyboardInterrupt: print('\nStopped.')
    except Exception as error:
        print(f'\nERROR: {error}', file=sys.stderr)
        print('On macOS: allow Terminal Bluetooth access in System Settings → Privacy & Security → Bluetooth.\nDisconnect LightBlue/other clients first. For a new test, reset the STM32 and wait for BLE READY.', file=sys.stderr)
        sys.exit(1)

if __name__ == '__main__': main()
