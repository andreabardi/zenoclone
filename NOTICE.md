# Zenoclone 1.0.0

Copyright © 2026 Andrea Bardi (ABSoft).

Zenoclone is an independent software project developed by ABSoft and is not affiliated
with, endorsed by, or sponsored by JAM Pedals. "JAM Pedals", "Zenotron", "TubeDreamer",
"Waterfall", and "Delay Llama" are trademarks or registered trademarks of JAM Pedals and
are used solely for descriptive purposes to identify the hardware unit that inspired this
DSP model.

## Independent implementation

Zenoclone is original code written by ABSoft in C++20. It is an independent digital
re-interpretation of the *sound* of a class of analogue effects. It is not a copy, clone,
reverse-engineered reproduction, emulation of proprietary circuitry, or licensed adaptation
of any JAM Pedals product.

- No JAM Pedals source code, firmware, hardware schematics, netlists, PCB layouts,
  bill-of-materials, service documentation, binaries or trade secrets were accessed,
  decompiled, disassembled or copied.
- Behavioural targets were derived from publicly observable acoustic behaviour, generally
  known analogue techniques (bucket-brigade devices, tube-style overdrive stages,
  first-order filtering, feedback delay topologies) and ABSoft's own measurements and
  design decisions. The internal algorithms, data structures and source code are ABSoft's
  own work and are documented in [docs/DSP_MODELS.md](docs/DSP_MODELS.md).
- The models are explicitly **not calibrated against the hardware** and are not intended
  to be, and do not claim to be, sonically identical to any JAM Pedals product.
- The user interface uses only original vector artwork drawn by ABSoft. No JAM Pedals
  logo, photograph, packaging artwork, manual page, screenshot or other trade dress of
  JAM Pedals is reproduced, distributed or embedded in this repository, in the plugin
  binary or in any Zenoclone documentation. Material that ABSoft is not entitled to
  redistribute is deliberately excluded from the repository.
- The product name "Zenoclone", the "ABSoft" brand and the visual identity of the plugin
  are distinct from JAM Pedals' marks and trade dress. The name identifies ABSoft's own
  software; it does not designate a JAM Pedals product, edition or family.

## Basis for referring use of third-party marks

Names of third-party products are mentioned only to describe what this free, non-commercial
DSP research project was inspired by and to help users understand the intended sound. This
is referential, descriptive and informative use, made in accordance with honest practices
in industrial and commercial matters, and in particular:

- it does not indicate, imply or suggest any affiliation, connection, sponsorship,
  authorisation, cooperation or endorsement by JAM Pedals;
- it does not present Zenoclone as originating from, being approved by or being compatible
  with, or interchangeable for, JAM Pedals in the sense of spare parts or accessories;
- it does not take unfair advantage of, and is not detrimental to, the distinctive
  character or reputation of the marks;
- it does not create, and is not intended to create, confusion in the mind of the public
  as to the commercial origin of the software;
- Zenoclone is distributed free of charge, without advertising, without sponsorship
  claims, and without any attempt to sell, licence or monetise the plugin or the marks.

Such use is consistent with the limits on the exclusive rights of trademark owners in the
European Union (Regulation (EU) 2017/1001, Article 15(2)), in Italy (Industrial Property
Code, Legislative Decree 10 February 2005, No. 30, Article 9, which permits use of another
party's sign for informative, descriptive or referential purposes, including indicating
the intended destination of a product, provided the use is faithful to the truth and
consistent with good practice) and in jurisdictions with comparable descriptive,
nominative or comparative-use doctrines (for example the fair-use and
referential-use case law applied under the United States Lanham Act). Where a court in a
given country applies a narrower standard, the descriptive references above are intended
to be severable: they may be removed without affecting the software itself.

## No hardware, sound-recording or content rights transferred

Zenoclone does not grant any right over JAM Pedals products, designs, marks or copyright.
Nothing in this repository should be read as a licence to reproduce, distribute or sell JAM
Pedals hardware designs, artwork, photographs, manuals or promotional material. Users who
wish to reproduce such material must obtain permission from its owner.

Any audio material a user generates with Zenoclone belongs to that user, subject only to
the terms of the software licence below and to the rights of third parties in the input
audio the user feeds into the plugin.

## Software licence

Zenoclone is free software: you can redistribute it and/or modify it under the terms of the
GNU Affero General Public License version 3 only (AGPL-3.0-only). See [LICENSE](LICENSE),
including sections 15–17 on warranty and liability. The Windows installer includes
the corresponding source under `Source`. See also https://github.com/andreabardi/zenoclone.

Zenoclone is distributed in the hope that it will be useful, but **without any warranty**;
without even the implied warranty of merchantability or fitness for a particular purpose.
See the licence text for the exact terms. Use of the plugin for recording, live performance
or commercial production is permitted under the licence; ABSoft accepts no liability for
damages, lost recordings, lost sessions, lost equipment or any other consequence of use.

Third-party components keep their own licences. JUCE 9.0.7 is vendored in
`third_party/JUCE` and is used under AGPLv3. The bundled VST3 SDK uses the MIT licence
(see VST3-SDK-MIT.txt in the installation directory). VST is a trademark of Steinberg
Media Technologies GmbH. This software is based in part on the work of the Independent
JPEG Group. See `third_party/JUCE/LICENSE.md` and `third_party/JUCE/JUCE.spdx.json` for the
full inventory. Complying with AGPLv3 for the combined work is the responsibility of every
redistributor.

## Trademark ownership

All trademarks, product names and logos mentioned in this repository remain the property of
their respective owners. Mention of a trademark is not a claim of ownership over it, and is
not an assertion that the corresponding product is free of rights.

If you represent JAM Pedals and would like any descriptive reference changed, narrowed or
removed, contact ABSoft and the request will be actioned in the released documentation and
in the plugin's user-visible text.

## Jurisdiction note

This notice is written to be effective in Italy, where ABSoft develops and publishes
Zenoclone, and in the jurisdictions where JAM Pedals operates and where its marks are
registered, including Greece and the United States. It states facts about the nature of
this project (independence, original implementation, non-commercial distribution, purely
descriptive use of third-party names) rather than legal advice, and those facts are
intended to hold in any country where the software is distributed.
