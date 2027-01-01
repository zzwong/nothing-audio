# Nothing and CMF audio profiles

[README](../README.md) · [Hardware test status](compatibility.md) · [Report a device](../CONTRIBUTING.md#report-a-device)

The desktop and CLI recognize **27 product IDs across 21 marketed models**. These are experimental profiles, not a list of 27 physically tested devices. Only Headphone (1) Pro (B192) settings reads have been tried on our hardware. All profiles have simulated reads and control tests. The app targets Bluetooth audio products, not phones, watches or chargers.

## Nothing

| Model | Product ID | Noise control | EQ | Spatial audio | Wear detection | Dual connection |
| --- | --- | --- | --- | --- | --- | --- |
| Headphone (1) | B170 | Full | Presets + editor | Tracking | Yes | Yes |
| Headphone (1) Pro | B192 | Full | Presets + editor | Tracking | Yes | Yes |
| Headphone (a) | B186, B198 | Full | Presets | Stage | — | Yes |
| Ear (1) | B181 | High/low | Presets | — | Yes | — |
| Ear (2) | B155 | Full | Presets | — | Yes | Read only |
| Ear (stick) | B157 | On/off¹ | Presets | — | Yes | — |
| Ear (a) | B162, B183 | Full | Presets | — | Yes | Yes |
| Ear | B171 | Full | Presets | — | Yes | Yes |
| Ear (3) | B173, B201 | Full | Presets | Fixed | Yes | Yes |
| Ear (3a) | B190 | Full | Presets | Fixed | Yes | Yes |
| Ear (open) | B174 | — | Presets | — | — | Yes |

## CMF

| Model | Product ID | Noise control | EQ | Spatial audio | Wear detection | Dual connection |
| --- | --- | --- | --- | --- | --- | --- |
| Headphone Pro | B175 | Full | Listening | Stage | — | Yes |
| Neckband Pro | B164 | Full | Presets | Fixed | — | Read only |
| Buds | B168 | Basic | Listening | — | Yes | Read only |
| Buds Pro | B163 | High/mid/low | Presets | — | Yes | — |
| Buds Pro 2 | B172, B187, B195 | Full | Listening | Fixed | Yes | Read only on B172/B187, writable on B195 |
| Buds 2 | B179, B197 | Full | Listening | Fixed | Yes | Yes |
| Buds 2 Plus | B184 | Full | Listening | Fixed | Yes | Yes |
| Buds 2a | B185 | Basic | Listening | — | — | Yes |
| Buds Neo | B193 | Full | Listening | Fixed | — | Yes |
| Clip Pro | B189 | — | Listening, read only | Fixed | — | Yes |

## Reading the tables

The tables describe what the app can offer **if the device returns a recognized state**. A dash means this app does not offer the feature. Low latency is queried on each profile. The desktop uses original illustrations shared by form factor, not exact renders of every hardware revision or color.

- **Full** means high, mid, low and adaptive cancellation plus transparency and off. **Basic** means cancellation, transparency and off. Ear (1) and Buds Pro have the listed strengths plus transparency and off.
- ¹ Ear (stick) cancellation is offered only when the third firmware component is `2`, for example `1.0.2.18`. Ear (1) uses legacy framing when its Bluetooth name is `Nothing Ear (1)` or `ear (1)`.
- **Presets** means Balanced, Bass, Treble and Voice. **Listening** uses separate CMF commands for Rock, Electronic, Pop, Vocals and Classical. Clip Pro has additional mode restrictions, so its preset is display-only. The app does not write Dirac presets.
- **Tracking** offers fixed or head-tracked audio, **Stage** offers Concert or Theatre, and **Fixed** offers fixed spatial audio. Each also has Off.
- **Read only** for dual connection avoids commands reported to restart some revisions. Change those in Nothing X instead.
- The eight-band editor is limited to B170 and B192 with a recognized saved slot. A shared preset command does not establish compatible advanced EQ storage.

## Evidence and limits

The illustrations are stylized views, not scale drawings or a way to identify hardware. Finish choices follow Nothing’s product pages, including [Headphone (1)](https://nothing.tech/products/headphone-1), [Headphone (1) Pro](https://nothing.tech/products/headphone-1-pro), [Ear (2)](https://us.nothing.tech/products/ear-2) and [CMF Buds Pro 2](https://nothing.tech/products/cmf-buds-pro-2), and the [Buds Neo launch](https://nothing.community/d/61543-cmf-buds-neo-india-launch). Availability varies by region. Changing a color affects only the illustration. Physical shortcuts can vary with customization and firmware.

The [profile table](../libs/headset/models.blood) is based on [FormalStudio’s protocol descriptions](https://github.com/FormalStudio/nothingctl/blob/b89088ec61ae1a77a2e75e365b4ff1c63057c611/docs/protocol.md), [PairFree’s device reports and table](https://github.com/Omega-Destroyer/PairFree/blob/67877f47ebce79ce2893799384f36ee48eb0e36e/docs/devices/nothing.md#all-models), [Nothing Toolbox’s B170 observations](https://github.com/marc-alexis-com/nothing-toolbox/blob/HEAD/docs/PROTOCOL.md) and our B192 reads. For example, B183 is mapped to Ear (a) as an alternate hardware ID in FormalStudio’s documentation, while PairFree gives it a project number. Reports from actual owners are especially valuable for alternate IDs.

Some CMF firmware has been reported to return inconsistent checksums. We do not accept corrupted frames. Devices requiring activation, a different service, or unsupported reply layouts may not respond. The app does not send activation, pairing, firmware or codec-change commands.

To add a profile, provide the product ID, firmware and a reproducible read without personal identifiers. Add a fixture to [the model tests](../tests/models.py). Distinguish a command acknowledgment from a confirmed change: check readback, physical effect and restoration before calling a write hardware-verified.
