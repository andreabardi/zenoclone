# Editor VST3
Target: source/PluginEditor.cpp, source/PluginEditor.h, source/ui/ZenLookAndFeel.h.
Mode: Operate. Build code-led: controlli JUCE nativi, nessun browser.

## Direction contract
THESIS: uno strumento da suonare, non una dashboard: l'ordine visivo DL/WF/TD
preserva il pannello hardware, mentre la catena audio resta TD→WF→DL.

OWN-WORLD: campi turchesi e viola, base blu notte, manopole crema smerlate,
footswitch metallici, fianchetti legno. Robot e pianeta vettoriali originali,
senza riutilizzare il marchio JAM o incorporare la fotografia nel plugin.

STORY: scegliere un preset, attivare i tre effetti, regolare il suono e il tap;
aprire Rear & Trimmers per espressione, routing e calibrazioni.

FIRST VIEWPORT: tela 1200×720, barra preset/scala/rear in alto; delay sul 40%
sinistro, waterfall centrale e drive a destra; cinque footswitch sotto.
Interazione distintiva: TAP tenuto aumenta feedback, HG/F breve cambia HG,
prolungato cambia Filter Mod. LED e meter leggono il processor.

FORM: seed: none (pinned), «genera la UI utilizzando come reference
una foto dell'outboard fornita dall'utente, non redistribuita nel repository». Scala
75–150%, cassetto secondario.

FINISH: unreviewed and undocumented is unfinished; this build ends with the finish review, the verdict, DESIGN.md, and every shipping raster carrying its provenance.
