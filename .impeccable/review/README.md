# Verifica UI nativa

Data: 11 dicembre 2026. Riferimento: foto dell'outboard fornita dall'utente (non
redistribuita nel repository).
Build nella cartella Release esistente; nessuna installazione di sistema.

## Evidenze renderizzate

- Front/rear a 900×540, 1200×720 e 1800×1080.
- `active-expression-1200.png`: effetti accesi e controlli assegnati EXP disabilitati.
- `error-rear-1200.png`: messaggio di stato rifiutato.

Catture prodotte con `createComponentSnapshot` dal codice JUCE corrente, non mockup.
Revisore indipendente tramite agente general nel ruolo di finish-reviewer Impeccable:
otto immagini e sorgenti esaminati. Corrette opacità delle manopole disabilitate
e cancellazione dell'errore dopo factory preset; ricontrollo mirato senza bloccanti.
Al 75% etichette secondarie e footer rimangono piccoli: preferire 100% o più.
Documento di design estratto da un agente general nel ruolo di documenter:
gli agenti specializzati nominali della skill non erano esposti dal runtime.

## Test eseguiti

- Build + CTest Release: exit 0, test 1,09 s.
- Build + CTest Debug: exit 0, test 4,73 s.
- Rigenerazione delle otto catture: exit 0.
- pluginval 1.0.4 strictness 10: SUCCESS su entrambi i bundle finali.
- Log: `build/Release/pluginval/` e `build/Debug/pluginval/`.
- Regressione: factory preset valido azzera `stateRejected`.
- 52 attachment, azioni footswitch e selezione delle scale verificate dal test.
- DSP/stato/MIDI e callback con controllo allocazioni Debug restano nei test.

## Limiti

Non eseguiti test manuali della nuova UI in DAW, mouse/tastiera, dialoghi file
o screen reader. Contrasto osservato, non certificato con misura strumentale.
Validatore Steinberg separato saltato perché non configurato.
Detector HTML/CSS e browser non applicabili: interfaccia nativa Windows JUCE.
Queste verifiche non attestano fedeltà sonora all'hardware.
