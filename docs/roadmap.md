# 🗺️ CareLink Roadmap

> CareLink is an experimental prototype, not a medical device. No real patient
> data, no clinical claims. See the disclaimer in the README.

## Where we are

The v0.2–v0.4 releases described features (secure pairing, Patient → Nurse →
Gateway telemetry, a stable system) that the code did not actually implement or
that did not build. The review in [`review-v0.4.md`](./review-v0.4.md) lists the
gaps. The project restarts from the foundations, one milestone at a time.

Rules for every milestone:

- one branch and one pull request per milestone;
- CI green on all three PlatformIO environments;
- no merge without the maintainer's explicit approval;
- the README and this roadmap state what actually works, nothing more.

## Milestones

| Milestone | Goal | Status |
| --------- | ---- | ------ |
| **M0** | It builds and it boots: all three environments compile locally and in CI, clear boot logs, real sensor drivers, honest docs | 🚧 in progress (awaiting hardware test and review) |
| **M1** | Reliable link: new (non backward-compatible) ESP-NOW protocol with node identity/roles, sequence numbers, ACK and retries; Patient → Nurse → Gateway chain | ⏳ planned |
| **M2** | Sensors and clinical logic: validated sensor readings; sSI kept only as an experimental informational index (no `SHOCK` alarm); infection rule 38.0 °C with HR > 100; desaturation as a separate alarm; persistence and hysteresis | ⏳ planned |
| **M3** | Security: authentication of ESP-NOW traffic, preferably at payload level | ⏳ planned |
| **M4** | Gateway: dashboard and SD logging reworked on top of M1–M3 | ⏳ planned |
| **M5** | MQTT to a local Mosquitto broker (cloud later) | ⏳ planned |
| **M6** | Escalation (nurse-first) | ⏳ planned |
| **M7** | Captive portal for setup | ⏳ planned |

## M0 checklist

- [x] `platformio.ini`: per-environment sources, HW-364A board definition, pinned platforms and libraries
- [x] Build blockers fixed (headers, duplicate config, signatures, Nurse identity placeholder, Gateway declarations/includes)
- [x] MAX30102 / MAX30205 through maintained libraries (no fake readings, no simulation mode)
- [x] GitHub Actions CI building `patient_node`, `nurse_node`, `gateway_m5stack`
- [x] Runtime CSV logs ignored by git
- [x] Boot logs on every node
- [ ] Hardware test on the maintainer's boards ([`hardware-test-m0.md`](./hardware-test-m0.md))
- [ ] Review and approval

## Later (unscheduled)

Ideas from earlier versions that are not planned yet: Doctor Node, LoRa mesh,
OTA updates, battery optimisation, enclosure, long-run reliability testing.
