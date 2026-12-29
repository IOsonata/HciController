# HCI command coverage

HciController does not maintain a hand-copied release command count in this
file. The command surface is source-defined and checked mechanically because a
static list becomes wrong as soon as the SDC profile moves.

Three command sources make up the externally reachable command surface:

```text
src/hci_sdc_nrfxlib.cpp   commands routed directly to nrfxlib SDC
src/hci_sdc.cpp           supplemental Core/profile/vendor routing
src/hci_controller.cpp    bridge-local HciController vendor diagnostics
```

The reusable hardware tooling accounts for the same surface through the public
Python package:

```text
python/hcicontroller/hci_commands_catalog.py
python/hcicontroller/hci_commands.py
python/hcicontroller/target_profile.py
```

`tests/command_coverage.py` resolves the real nrfxlib opcode values, reads both
SDC dispatch tables and the bridge-local command routes, and requires every
exposed opcode to be either in the broad command profile or in explicit
target-profile coverage. An opcode exposed by the firmware but not driven by the
release tooling is a test failure. An opcode driven by the tooling but not
exposed by the firmware is also a failure.

Run the release form of the check with the real nrfxlib tree available:

```sh
make -C tests run
```

The nRF52840 test Makefile defaults to the pinned sibling
`$(ROOT)/../external/sdk-nrfxlib_3.4`, matching its SDC headers and archives. If nrfxlib is elsewhere, pass an absolute
path:

```sh
make -C tests run NRFXLIB_DIR=/absolute/path/to/sdk-nrfxlib_3.4 \
    NRFXLIB_LM20_DIR=/absolute/path/to/sdk-nrfxlib
```

A release run is incomplete if the real-header SDC tests are skipped.

## Release profile

`include/hci_core_profile.h` sets the nRF52840 release profile to Bluetooth Core
6.3. The profile is the intersection of what the product exposes and what the
selected nRF52840 multirole SoftDevice Controller can actually support. It is
not a Bluetooth SIG qualification claim.

The exposed command families include:

- Controller/Baseband, information and status commands used by normal LE hosts;
- connection management and filter accept list;
- privacy/resolving-list control;
- LE encryption and key-request handling;
- data length and PHY control;
- legacy advertising/scanning;
- extended advertising/scanning/initiating;
- periodic advertising, periodic synchronization and sync transfer;
- PAwR command paths supported by the configured SDC resources;
- LE Power Control and path-loss reporting;
- Sleep Clock Accuracy update/request support;
- connection subrating;
- Extended Feature Set support;
- Direct Test Mode command versions exposed by the SDC profile;
- connected and broadcast isochronous setup/data-path/test commands;
- Core 6.2 Frame Space Update and Shorter Connection Intervals command paths;
- Channel Sounding (LE CS commands) on nRF54LM20 only, through
  `src/hci_sdc_feat_cs.cpp`;
- Nordic SDC vendor commands used by the release profile;
- HciController vendor diagnostics and transport-integrity commands.

`python/hcicontroller/hci_commands.py` assembles the exact release command
profile and safe probe payloads from the base catalog plus supplemental and
local rows. That assembled profile is what release testing executes against
hardware. There is no second command-profile implementation under the test
tree.

## Bluetooth Core 6.3 Running Out of Bits

Core 6.3 introduces versioned commands for a 251-octet Supported Commands
bitmap and a 255-octet LE Event Mask. Those v2 commands are conditional:
a Controller is required to implement the supported-commands v2 command
when it supports command bits beyond the original 64 octets, and the LE
event-mask v2 command when it supports LE event bits beyond the original
8 octets. The original commands retain their existing sizes.

HciController's nRF52840 SDC 3.4 profile uses the legacy command and event
mask ranges. The v2 extensions must not be advertised unless the selected
SDC library actually supports the extended command/event facilities. Core
version reporting alone is not evidence of those capabilities.

The nRF54LM20 project links the Channel Sounding command table when
`HCI_SDC_CS_COUNT` is nonzero. All 18 commands fit in the original 64-octet
bitmap, including the v2 capability commands at octet 49, bits 2 and 3.
The nRF52840 and nRF5340 network core leave all 18 bits clear.

The LM20 host test checks command routing, responses, Inline PCT Transfer
settings and PHY-specific RTT fields against the current SDC headers.
Two-controller over-the-air validation is deferred.

## Supported Commands bitmap

`HCI_Read_Local_Supported_Commands` is built from the actual standard command
surface. A host test checks the bitmap and the dispatch table against one
another in both directions where the Bluetooth Core specification assigns a
Supported Commands bit.

Supplemental and vendor commands that do not map into that standard bitmap are
covered separately by the release tooling; they are not made invisible just to
make the bitmap test simpler.

## Commands deliberately not advertised

Controller-to-host ACL flow control is not advertised. In the current nRF52840
SDC configuration, Host Buffer Size is refused by the controller with status
0x11. Advertising the three host-flow-control commands would therefore promise
a capability the controller does not provide. Their rows and Supported Commands
bits remain absent together.

Direction Finding is outside the nRF52840 target profile.

The nRF52840 also does not provide encrypted isochronous-channel packets in the
current SoftDevice Controller. That is a link-layer hardware/controller
limitation, not an HCI transport limitation; the unencrypted CIS/BIS command and
ISO data paths remain exposed.

## LE Read Supported States

The multirole SDC archive does not provide the older direct
`sdc_hci_cmd_le_read_supported_states` entry point used by some SDC variants.
HciController supplies the product-level LE Supported States result in
`src/hci_sdc.cpp` instead. The host test verifies that the concurrency claim is
backed by the configured Central, Peripheral, advertising, scanning and
parallel scan/initiate resources.

This is intentionally different from inventing an unsupported SDC command: the
returned state bitmap describes the product's configured concurrency profile and
is checked against that profile.

## Public and static random addresses

The nRF52840 board does not carry a programmed public Bluetooth device address,
so `HCI_Read_BD_ADDR` reports all zeroes. A host must not assume public address
type 0x00 is available just because the command exists.

The I-SYST `Read Static Address` command (`0xFFF3`, below) reports the static
random identity derived from FICR. The hardware harness resolves an identity
before running advertising, scanning or initiating procedures so a missing
public address is not misdiagnosed as a failure of the following HCI command.

## HciController vendor diagnostics

HciController exposes three diagnostic vendor commands. `0xFFF0` is
routed by the SDC command layer, while `0xFFF1` and `0xFFF2` are consumed by the
generic bridge before SDC dispatch. All three are part of the externally
reachable HCI surface and are included in the command-coverage check and broad
hardware probe. The I-SYST commands from `0xFFF3` on are in the next section.

`0xFFF0` is VS Read Counters. It reports counters spanning the H:4 parser,
transport, bridge and SDC routing paths without issuing a radio command.

The wire schema is versioned in `hci_counters.h`. Fields are appended and the
schema version is raised; existing fields are not renumbered. The public Python
library checks that its decoder and the firmware schema stay in agreement.

One reason the counters exist is the measured nRF52840 SDC ACL behavior: a
packet beyond the controller-advertised ACL credit can be accepted by the SDC
API without ever producing a matching Number Of Completed Packets event. The
routing layer therefore enforces the known host credit after LE Read Buffer Size
has established it and counts any overrun it refuses.

`0xFFF1` is the HciController transport-integrity loopback. The host supplies a
sequence number, non-zero PRBS8 seed and up to 240 PRBS octets. The Command
Complete reports controller-side validation, CRC32 and the exact payload
received. A payload-length sweep exercises Event-IN sizes 16 through 256 bytes
and is transport-independent: it works through UART H:4, CDC H:4 and native USB.

`0xFFF2` returns the native USB pre-transmit Event-IN validation history. The
snapshot contains a version/count followed by the last eight legacy Event-IN
records with sequence, length/structural flags, event code, CRC32, first eight
bytes and last eight bytes. It is read-only and the snapshot is taken before
its own Command Complete enters USB, so the reply does not overwrite the event
history it is reporting. A build without the strong USB platform hook answers
Unknown HCI Command.

## I-SYST vendor commands

`0xFFF3` to `0xFFFB` are I-SYST commands, consumed by the bridge ahead of SDC
like `0xFFF1`, on every host transport. They serve a host that runs on a part
with no Bluetooth identity and no crypto of its own: the IOsonata HCI host on
an nRF91, on the nRF5340 application core or behind a USB dongle. Every one
answers with a Command Complete whose first return octet is the HCI status.
The layouts are in `hci_vendor.h`.

| Opcode | Command | Parameters | Returns |
| --- | --- | --- | --- |
| `0xFFF3` | Read Static Address | none | `addr[6]`, LSB first, top two bits set |
| `0xFFF4` | Crypto Supported | none | bitmap, 4 octets LE |
| `0xFFF5` | AES-CMAC | `key[16]`, `len`, `msg[len]` | `mac[16]` |
| `0xFFF6` | AES-CCM | `flags`, `key[16]`, `nonce_len`, `nonce`, `aad_len`, `aad`, `tag_len`, `msg_len`, `msg`, (`tag` on decrypt) | `out[msg_len]`, (`tag` on encrypt) |
| `0xFFF7` | Random | `len` (1 to 251) | `rand[len]` |
| `0xFFF8` | SHA-256 | `len`, `msg[len]` | `digest[32]` |
| `0xFFF9` | HMAC-SHA-256 | `key_len`, `key`, `msg_len`, `msg` | `mac[32]` |
| `0xFFFA` | ECDSA P-256 Sign | `priv[32]`, `hash[32]` | `sig[64]` |
| `0xFFFB` | ECDSA P-256 Verify | `pub[64]`, `hash[32]`, `sig[64]` | none, status Success or Authentication Failure |

`Read Static Address` exists because `HCI_Read_BD_ADDR` is the public address
and the part has none. Answering `Read BD_ADDR` with the FICR value would make
a Linux or Zephyr host advertise it as public; the vendor command keeps the
two apart, and a host that knows it sets the value with `LE Set Random
Address`. A target with no factory address answers Unsupported Feature.

The crypto commands run on the IOsonata engines the target links for its own
link layer, software AES, SHA-256 and micro-ecc today, over the entropy source
of the part. A host asks `Crypto Supported` once: `Random` and `ECDSA Sign`
are left out of the bitmap on a build with no entropy source and answer
Unsupported Feature. A CCM decrypt whose tag does not check and a signature
that does not verify answer Authentication Failure (0x05). A length that does
not add up to the parameter count answers Invalid HCI Command Parameters.

The target supplies the hook `HciVendorStaticAddr`; `hci_vendor_nrf.cpp` has
the Nordic one. The entropy source comes from the IOsonata `Crypto` object. A build without `hci_vendor.cpp`
answers these opcodes Unknown HCI Command.

## Handler rules

Fixed-size handlers take parameter/return sizes from the nrfxlib types and pin
wire-critical sizes with static assertions where needed.

Variable-length commands validate the complete HCI Parameter_Total_Length
against the count fields inside the command before calling SDC. This is exact,
not merely a minimum-length check. SDC command structures contain trailing
arrays and a short packet with a larger count must not be allowed to read bytes
left in a reused receive buffer.

Each dispatch entry also declares the response kind. Commands that complete
asynchronously use Command Status; synchronous commands use Command Complete.
The distinction is part of the host test coverage because a host waiting for the
wrong completion form behaves like the controller never answered.

## Vendor symbol availability

The nrfxlib headers describe a broader API than every library variant exports.
A declaration in a header is therefore not proof that the selected nRF52 archive
contains the entry point.

Run:

```sh
python3 tests/sdc_symbols.py ../external/sdk-nrfxlib_3.4/softdevice_controller/lib/nrf52/hard-float/libsoftdevice_controller_multirole.a
```

The symbol check reports missing functions named by the release dispatch table.
A new nrfxlib revision is not release-ready until this check and the real-header
dispatch/resource tests pass.

## Release hardware coverage

The broad command probe drives the assembled profile against a real controller
and handles state requirements such as a live connection, an advertising set, a
periodic sync or explicit operator consent. Commands that require a second radio
or a specific role are exercised by the two-controller release phases rather
than by sending them in a meaningless state and treating Command Disallowed as
proof of support.

The full release runner is:

```sh
python3 tests/harness/hcicontroller/release_test.py --help
```

The same command/event and transport modules are available to user validation
programs through `python/hcicontroller/`; see [python/README.md](python/README.md).

See [tests/README.md](tests/README.md) and
[tests/harness/README.md](tests/harness/README.md) for the source checks,
hardware harness, and validation entry points.
