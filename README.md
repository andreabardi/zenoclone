# Zenoclone

Zenoclone è un plugin audio VST3 per Windows di ABSoft, sviluppato in C++20 con JUCE. Il progetto si ispira al multieffetto analogico JAM Pedals Zenotron.

## Stato

Scaffolding compilato in Debug per Windows x64: audio passthrough mono/stereo,
nessun DSP, editor provvisorio con il nome del plugin. Nessuna UI definitiva.

## Documenti di riferimento

- [Specifica di progetto](references/Zenotron_specifica_unificata_v2_1.md)
- [Immagine di riferimento per l’interfaccia](references/zenotron-outboard.jpg)

## Obiettivo di build

Visual Studio 2026 Community, CMake e JUCE. L’unico formato previsto è VST3 per Windows.

## Compilazione Debug

Toolchain verificata: Visual Studio 2026 Community, MSVC 19.52.37029,
CMake 4.3.1-msvc1 e Ninja 1.13.2.
Eseguire dalla radice del repository in un **x64 Native Tools Command Prompt**
di Visual Studio 2026:

```bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl
cmake --build build
```

In questa sessione l'ambiente MSVC è stato inizializzato con
`C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat`,
importandolo in PowerShell 7 prima di eseguire i comandi CMake.
Lo standard richiesto dal progetto è C++20.

Bundle prodotto:

```text
build\Zenoclone_artefacts\Debug\VST3\ABSoft Zenoclone.vst3
```

La cartella `.vst3` è il bundle completo: non copiare soltanto la DLL interna.
La build non installa il plugin nelle cartelle di sistema.

Ultima verifica: configurazione e build terminate con codice 0; manifest generato
dal helper VST3 con nome `ABSoft Zenoclone`, produttore `ABSoft`, versione `0.0.1`.
Il bundle contiene la DLL x64 e `Contents\Resources\moduleinfo.json`.
Il linking incrementale è disabilitato sul solo target VST3 Debug per evitare
un file `.ilk` nel bundle.
L'utente ha confermato caricamento e apertura in Gig Performer, passthrough audio
e validazione. Queste verifiche sono state eseguite dall'utente, non dall'agente;
strumento e dettagli della validazione non sono stati specificati.

## Dipendenza JUCE

JUCE **9.0.7** è inclusa in `third_party/JUCE`; CMake controlla la versione.
Archivio originale:
<https://github.com/juce-framework/JUCE/releases/download/9.0.7/juce-9.0.7-windows.zip>

SHA-256 verificato:
`b3c26d6d036608d91e8bfd369ee462c88ff20896baef1350fec3d98ec36c8c1d`.

JUCE è disponibile sotto AGPLv3 o licenza commerciale. Per distribuire un plugin
proprietario può essere necessaria una licenza commerciale JUCE; vedere
`third_party/JUCE/LICENSE.md`. Questo scaffolding non stabilisce la licenza del
prodotto ABSoft.
