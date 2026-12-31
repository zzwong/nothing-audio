# Expanding device support

[Current compatibility](compatibility.md) · [Report a device](../CONTRIBUTING.md#report-a-device)

**Research, not a support list.** Only Headphone (1) Pro (B192) has been connected to this app. The useful boundary is Bluetooth audio devices with compatible Nothing controls, not every product sold by Nothing. Phones, watches, chargers and firmware updates are separate projects.

## First candidates

| Model | Reported IDs | Why it matters |
| --- | --- | --- |
| Nothing Headphone (1) Pro | B192 | Baseline. Verify a reversible setting and restoration on real hardware before widening write access. |
| Nothing Headphone (1) | B170 | Closest documented sibling. Nothing Toolbox records actual device responses for this model. Start with model, firmware, battery and noise-control reads. |
| Nothing Headphone (a) | B186, B198 | One product name appears under two IDs. Keep the IDs separate until both have evidence. Do not assume wear detection. |
| Nothing Ear | B171 | Good first earbud candidate with public device reports. Needs separate left, right and case battery states, including missing components. |
| Nothing Ear (2) | B155 | Existing Linux and Omarchy work is useful for comparison. Verify control replies and firmware behavior independently. |
| Nothing Ear (open) | B174 | A useful test of whether the app can omit ANC entirely rather than showing a broken control. |
| CMF Buds Pro 2 | B172, B187, B195 | Multiple product IDs and reported framing differences. Treat as a later family, not a headset alias. |

## How to add a model

1. Separate discovery from identification. Treat Bluetooth names as hints. Keep a known service, a single selected device and a verified product reply as boundaries. Unknown products should receive no settings writes.
2. Record evidence by product ID **and firmware**. Mark each feature as unknown, read verified or write verified. Do not infer every control from a successful battery read. Keep frame validation even where another client accepts malformed replies.
3. Start with read-only fixtures. Compare reported state with physical button changes, test reconnect and verify the app does not disturb playback. Never publish raw device logs or identifiers.
4. Give each form factor an honest presentation. A headset has one battery; earbuds may have two buds and a case. Show a neutral icon until there is original artwork for the model. Reuse an illustration only for hardware that actually looks alike.
5. Enable individual writes only after an owner confirms the change, its physical effect and restoration. An acknowledgment alone is insufficient. Leave advanced EQ until the data format and saved-state behavior are verified.

## Evidence and disagreements

- [Nothing Toolbox’s B170 protocol](https://github.com/marc-alexis-com/nothing-toolbox/blob/HEAD/docs/PROTOCOL.md) distinguishes observations from inference. Its B170 findings do not prove B192 behavior.
- [PairFree’s device table](https://github.com/Omega-Destroyer/PairFree/blob/67877f47ebce79ce2893799384f36ee48eb0e36e/docs/devices/nothing.md#all-models) covers 26 product IDs, not 26 verified products. It includes real reports and untested entries derived from feature tables.
- [FormalStudio’s nothingctl](https://github.com/FormalStudio/nothingctl/blob/b89088ec61ae1a77a2e75e365b4ff1c63057c611/README.md) is a different project. Its table lists B186 for Headphone (a); PairFree also lists B198. The tables differ on some feature sets. Treat them as leads, not interchangeable implementations.
- [Nothing Earbuds for Omarchy](https://github.com/NitzanSelwyn/omarchy-nothing-headphones) reports Ear (2) verification. [CMF Headphones for Omarchy](https://github.com/SoftARV/omarchy-cmf-headphones) separates a shell widget from Bluetooth control.
