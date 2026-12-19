# Optional ESP-NOW verification prototype

1. First prove standalone IR replay with the TV and with the capture sketch (same pulse-distance value and 24 bits).
2. In the transmitter's `verification_link.h`, set the non-verifier branch PEER to the receiver's Wi-Fi station MAC. In the verifier's copy, set the VERIFIER_ROLE branch PEER to the transmitter's station MAC. The address placeholders are all zeros for privacy. Both boards use channel 1, unencrypted point-to-point ESP-NOW. Do not publish real device MACs if privacy matters.
3. Upload RemoteVerifier to ESP32-S3 using GPIO16; check its readiness log.
4. Set ENABLE_ESPNOW_VERIFICATION to 1 in RemoteTransmitter, upload and enter POWER.
5. Confirm MATCH on both monitors and block the optical path to confirm NO_IR (or an appropriate failure). Test a mismatching IR source separately.
6. A READY timeout means no optical frame is sent. A verification timeout means no return packet was received. MATCH means the receiver decoded the expected 24-bit value, not that the TV took action.

The ESP-NOW packet has a 32-bit sequence ID, expected value, actual value, one-byte type and three reserved bytes (16 bytes). Both boards use the same packet structure and filter callbacks by peer address. The callbacks queue packets; the main loop sends IR or compares data. This test prototype uses an unencrypted link and is not meant to authenticate a remote command or secure devices.

Potential limitations: unrelated optical traffic may cause mismatch; the first decoded frame is compared, post-first repeats are not counted, and optical coverage depends on placement. This mode has not been compiled or tested on physical hardware.
