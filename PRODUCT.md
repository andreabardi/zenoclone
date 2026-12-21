# Zenoclone di Andrea Bardi
<!-- impeccable:product-schema 1 -->

## Platform
Native Windows, VST3 JUCE. Non è web, iOS o Android; questi sono gli unici
valori previsti dal template Impeccable, quindi non ne dichiariamo uno falso.

## Stack
C++20, CMake, JUCE 9.0.7, Visual Studio 2026 Community.

## Product Purpose
Multieffetto stereo per DAW, ispirato allo Zenotron: TubeDreamer → Waterfall →
Delay Llama. Il primo utilizzo verificato dall'utente è in una DAW Windows.

## Capabilities and Constraints
Solo Windows VST3. 56 parametri APVTS v2; nessuna modifica degli ID per la UI.
Modelli analogici preliminari, non fedeltà sonora certificata.
La build Release deve mantenere il percorso attuale per facilitare il reload.

## Brand Commitments
Nome Zenoclone, produttore Andrea Bardi. L'utente ha indicato una foto dell'outboard
come riferimento UI (non redistribuita nel repository) e richiede la skill Impeccable.
Il precedente rinvio della UI è superato dalla richiesta esplicita di generarla.

## Evidence on Hand
Specifica unificata, documento chip e `docs/DSP_MODELS.md`. La foto hardware e il
manuale PDF della terza parte non sono redistribuiti in questo repository.
Nessun confronto sonoro A/B con hardware disponibile.
