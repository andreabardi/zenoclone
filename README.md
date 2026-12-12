# Zenoclone

Zenoclone è un plugin audio VST3 per Windows di ABSoft, sviluppato in C++20 con JUCE. Il progetto si ispira al multieffetto analogico JAM Pedals Zenotron.

## Stato

Prototipo DSP compilato in Debug e Release per Windows x64: catena
TubeDreamer → Waterfall → Delay Llama, 56 parametri APVTS v2, stato,
tap/sync, espressione MIDI e 32 proposte di preset factory.
Editor nativo ispirato alla foto dell'outboard: pannelli DL/WF/TD, manopole crema,
fianchetti legno, cinque footswitch, selettore factory, Load/Save e Rear & Trimmers.
Scala selezionabile 75/100/125/150%; dimensione base 1200×720.
I modelli non sono calibrati contro l'hardware: limiti e ipotesi sono descritti
in [docs/DSP_MODELS.md](docs/DSP_MODELS.md).

## Documenti di riferimento

- [Specifica di progetto](references/Zenotron_specifica_unificata_v2_1.md)
- [Manuale hardware](references/online_manual_final.pdf)
- [Riferimenti chip preliminari](references/JAM_ZENOTRON_Chip_DSP.md)
- [Modelli DSP, fonti e differenze deliberate](docs/DSP_MODELS.md)
- [Immagine di riferimento per l’interfaccia](references/zenotron-outboard.jpg)
- [Contesto prodotto](PRODUCT.md) e [sistema visivo](DESIGN.md)

## Obiettivo di build

Visual Studio 2026 Community, CMake e JUCE. L’unico formato previsto è VST3 per Windows.

## Compilazione e test

Toolchain verificata: Visual Studio 2026 Community, MSVC 19.52.37029,
CMake 4.3.1-msvc1 e Ninja 1.13.2.
Da PowerShell 7, nella radice del repository:

```powershell
pwsh -NoLogo -NoProfile -NonInteractive -File scripts/build.ps1 -Configuration Debug -Test
pwsh -NoLogo -NoProfile -NonInteractive -File scripts/build.ps1 -Configuration Release -Test
```

Lo script trova Visual Studio Community tramite `vswhere` e importa l'ambiente
MSVC da `vcvars64.bat`. Nell'ambiente verificato il percorso è
`C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat`,
con standard C++20. I comandi CMake eseguiti per Debug sono:

```bat
cmake -S . -B build/Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl
cmake --build build/Debug --parallel 4
ctest --test-dir build/Debug --output-on-failure
```

Bundle prodotto:

```text
build\Debug\Zenoclone_artefacts\Debug\VST3\Zenoclone.vst3
build\Release\Zenoclone_artefacts\Release\VST3\Zenoclone.vst3
```

La cartella `.vst3` è il bundle completo: non copiare soltanto la DLL interna.
La build non installa il plugin nelle cartelle di sistema.
Eventuali vecchi bundle `ABSoft Zenoclone.vst3` nella directory `build/`
appartengono allo scaffolding precedente e non sono i prodotti aggiornati.

Ultima verifica: configurazione, build e CTest Debug/Release terminati con codice 0;
nome `Zenoclone`, produttore `ABSoft`, versione `0.0.2`.
Il bundle contiene la DLL x64 e `Contents\Resources\moduleinfo.json`.
Il linking incrementale è disabilitato sul solo target VST3 Debug per evitare
un file `.ilk` nel bundle.
Test interni a 44,1/48/88,2/96/192 kHz: DSP, routing, tap, Trails, stato,
MIDI e blocchi variabili. In Debug il controllo CRT non ha rilevato allocazioni
nei callback coperti dai test. Non è una prova universale di sicurezza real-time.

pluginval **1.0.4**, strictness **10**: **SUCCESS** su Debug e Release con la
nuova UI, anche aperta durante processing e automazione. Per ripetere:

```powershell
pwsh -NoLogo -NoProfile -NonInteractive -File scripts/validate.ps1 -Configuration Debug -Pluginval 'C:\percorso\pluginval.exe'
```

Il percorso a pluginval va fornito; lo script non lo scarica.
Log in `build/Debug/pluginval/stdout.txt` e `stderr.txt` (analoghi in Release).
Il validatore Steinberg separato è stato saltato perché non configurato.
L'utente ha confermato caricamento e passthrough anche del prototipo DSP,
prima della nuova UI; non è una verifica sonora dei singoli effetti.
Restano da verificare utilizzo manuale della nuova UI nella DAW, ascolto A/B hardware,
prestazioni CPU in DAW, aliasing e percorso audio float64 (non implementato).

## Utilizzo della UI

I tre effetti partono in bypass: premere DL, WF e TD per attivarli, oppure
scegliere un preset factory. Gli stati ON/OFF sono visibili sopra i footswitch.
Le manopole accettano trascinamento, testo numerico e doppio clic per il default.

TAP: tre pressioni impostano il tempo; tenere premuto aumenta il feedback fino
al rilascio. HG/F: clic breve commuta High Gain; pressione di almeno 500 ms
commuta Filter Mod. Rear & Trimmers espone routing, espressione, MIDI Learn,
oversampling e calibrazioni. Con espressione attiva i controlli assegnati sono
disabilitati come sull'hardware. Load/Save legge/scrive lo stato `.zenoclone`.
Disegni vettoriali originali: nessun logo JAM o ritaglio della foto distribuito.

I test UI verificano 52 attachment, azioni footswitch e selezione delle scale;
non sostituiscono un test manuale di mouse, tastiera, dialoghi file o screen reader.
Le catture native front/rear a 900/1200/1800 px, più stato attivo/espressione ed
errore, si rigenerano dopo la build:

```powershell
& '.\build\Release\ZenocloneTests_artefacts\Release\ZenocloneTests.exe' --ui-snapshots "$PWD\.impeccable\review"
```

La Release aggiorna sempre il bundle già indicato sopra. Se la DAW usa una copia
installata in `C:\Program Files\Common Files\VST3`, chiuderla e sostituire l'intero
bundle installato con quello nuovo, quindi ricaricare/rescansionare il plugin.

## Dipendenza JUCE

JUCE **9.0.7** è inclusa in `third_party/JUCE`; CMake controlla la versione.
Archivio originale:
<https://github.com/juce-framework/JUCE/releases/download/9.0.7/juce-9.0.7-windows.zip>

SHA-256 verificato:
`b3c26d6d036608d91e8bfd369ee462c88ff20896baef1350fec3d98ec36c8c1d`.

JUCE è disponibile sotto AGPLv3 o licenza commerciale. Per distribuire un plugin
proprietario può essere necessaria una licenza commerciale JUCE; vedere
`third_party/JUCE/LICENSE.md`. Il progetto non stabilisce la licenza del
prodotto ABSoft.
