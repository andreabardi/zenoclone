# Modelli DSP e calibrazione

## Stato e fonti

Modelli ibridi white-box/grey-box, non replica circuitale completa né emulazione già
calibrata contro uno Zenotron. Non abbiamo schemi, BOM verificata, acquisizioni di
risposta, THD o registrazioni A/B dell'hardware. La UI nativa usa la foto come
riferimento visivo; non certifica la corrispondenza sonora con l'hardware.

Fonti lette: specifica unificata v2, manuale `online_manual_final.pdf`, documento
`JAM_ZENOTRON_Chip_DSP.md` e i riferimenti web seguenti.

* [Xvive MN3007, pagina ufficiale](https://xvive.com/audio/product/mn3007/) e
  [datasheet Xvive, 4 pagine](https://eadn-wc04-3257698.nxedge.io/audio/wp-content/uploads/sites/2/2021/11/Xvive_MN3007_DATASHEET.pdf):
  letti anche i grafici e il circuito applicativo con MN3101.
* [Panasonic MN3101, copia del datasheet](https://agelectronica.lat/pdfs/textos/M/MN3101.PDF):
  lette le 4 pagine; generazione di due fasi, divisione per due, VGG e vincoli di carico.
* [Nisshinbo NJM4558](https://www.nisshinbo-microdevices.co.jp/en/pdf/datasheet/NJM4558_E.pdf):
  datasheet consultato, valori tipici 3 MHz, 1 V/µs, guadagno ad anello aperto 100 dB.
* [SA571 ON Semiconductor](https://www.onsemi.com/pdf/datasheet/sa571-d.pdf) e
  [note Philips NE570/571/SA571](https://aionfx.com/app/files/datasheets/philips-ne570-ne571-sa571-application-notes.pdf):
  risultati indicizzati sulla struttura rettificatore/gain cell e costante `10k × Crect`.
  Il download diretto del datasheet SA571 è stato bloccato (HTTP 403):
  non si dichiara una verifica integrale di quel PDF.

Nessun codice di librerie WDF, neurali o altri progetti è stato importato.
La sola dipendenza rimane JUCE 9.0.7.

## Waterfall: Xvive MN3007 + MN3101

Scelta esplicita dell'utente, sostituisce MN3207. Confermati dal datasheet Xvive:
1024 stadi, clock di fase 10–100 kHz, ritardi 5,12–51,2 ms.
Il MN3101 genera CP1 e CP2 in opposizione con `fclock = fosc / 2`;
quindi `Td = N/(2 fclock) = N/fosc`. Il circuito applicativo Xvive usa MN3101.
Non si presume che alimentazione e bias MN3207 siano intercambiabili con MN3007:
i dati MN3007 sono caratterizzati a VDD −15 V/VGG −14 V; MN3101 deve condividere
un'alimentazione compatibile e rispettare i limiti di carico/dissipazione.
Il plugin non certifica un circuito elettrico né ricava le tensioni interne
dall'alimentatore 12 V dichiarato nel manuale Zenotron.

Calibrazione in `source/dsp/AnalogCalibration.h`: centro 12 ms, escursione massima
±3 ms in Chorus e ±6,8 ms in Vibrato. Sostituisce la precedente ipotesi 4–6 ms:
il vecchio minimo poteva eccedere i 100 kHz del nuovo riferimento. La modulazione
resta nel range ammesso senza appiattire normalmente le creste per clipping dei tempi.
Restano i range APVTS v2 (Speed 0,08–14 Hz), non quelli alternativi del documento chip.
I filtri AA/ricostruzione restano due sezioni TPT per lato, nominalmente 10,5 kHz
come nella specifica unificata, limitati ulteriormente da `0,4 × fclock`.
Centro, escursioni e rapporto banda/clock sono ipotesi, non misure dei pedali JAM.

`BBDModel` combina delay Hermite, saturazione, compander dinamico indipendente
per canale, rumore elettronico filtrato con seed distinti e banda dipendente
dal clock. I modi Opposite/DW/Linked e il ramo dry restano separati.
Non si simulano i 1024 condensatori, le commutazioni CP1/CP2, il clock leakage
coerente o la cancellazione delle due uscite analogiche. MN3101 è rappresentato
dalla relazione frequenza/ritardo, non da una simulazione transistor-level.

## TubeDreamer

`DiodeFeedback` risolve la KCL di una rete non invertente di riferimento:

```text
d/Rf + C × (d-dprecedente) × fs
  + Is × [exp(d/nVT) - exp(-d/2nVT)] = Vin/Rg
```

Un diodo in un verso e due in serie nell'altro. Newton con bracket monotono e
bisezione di salvaguardia, massimo 24 iterazioni, calcolo in double.
Resistenze e capacità ipotizzate: Rg 4,7 kΩ, Cfeedback 51 pF.
La conversione 4 V/full-scale e i rail ±4,5 V sono calibrazioni, non headroom
misurato dello Zenotron. L'op-amp aggiunge polo GBW/guadagno, guadagno aperto
finito e slew limit; non è il macromodello completo NJM4558.

Dal nuovo documento chip si adottano Full 30 Hz, Traditional 720 Hz,
guadagno 1–100×, HG 2×, LPF 5,5 kHz e DC blocker 5 Hz. Questi sostituiscono
esplicitamente le precedenti ipotesi Full 180 Hz, gain +12…+42 dB, HG +14 dB.
Il dry resta full-range; nessun ulteriore HPF viene inserito nel ramo dry.
Oversampling APVTS invariato 2×/4×/8×, non 16×.
I tre percorsi vengono mantenuti attivi e allineati per commutarli senza
riallocazioni né cambi di latenza: costo CPU da profilare in un host reale.

## Compander e Delay Llama

Compressione 2:1 con rilevamento medio rettificato dell'uscita e soluzione
implicita del gain cell; espansione 1:2 con rilevamento dell'ingresso.
La coppia senza filtri/saturazione è complementare anche dinamicamente.
Costante 20 ms, equivalente iniziale a 10 kΩ × 2 µF, non valore RC verificato
nel dispositivo. Gli attacchi possono saturare il BBD; non si applica una
compressione statica istantanea a ogni campione.

Delay: enfasi/de-enfasi complementare 6 dB ad alta frequenza (polo 3 kHz),
LPF ingresso 6 kHz, uscita 5 kHz, loop LPF 3,5 kHz e HPF 80 Hz, oltre al
Filter utente nel loop. Due percorsi indipendenti, fino a 600 ms.
12288 stadi equivalenti per canale sono una calibrazione teorica
(3 × 4096), non il numero di chip identificato. A 20 ms questo implica un
clock virtuale oltre il range nominale di un MN3205: il requisito di tempo
del plugin è mantenuto, ma il modello non è una catena MN3205 fisicamente
convalidata su tutto il range. Nessuna assegnazione MN3101 al Delay è dedotta
dalla scelta fatta per Waterfall.

Il feedback sopra unità è limitato dalla saturazione; in bypass Trails
chiude l'ingresso e limita il feedback sotto unità. Il rumore viene modulato
dall'attività per non creare oscillazioni dal silenzio digitale.
I tre pattern PS restano proposte, perché il manuale non fornisce intervalli.
Pitch Bend EXP: heel neutro, toe riduce il tempo di un semitono; curva/direzione
ancora da confrontare con l'hardware.

## Precisione, controlli e verifiche

Solver, inviluppi e de-enfasi usano double; buffer, filtri TPT e interfaccia audio
sono float32. Non è implementato un percorso audio float64 completo.
Gli ID/default/range APVTS v2 e la persistenza dello stato non sono rinominati.
I preset già costruiti con il prototipo possono suonare diversamente dopo queste
modifiche: non vengono presentati come preset calibrati dell'hardware.

Test automatici: residuo KCL, asimmetria dei diodi, complementarità e memoria del
compander, decadimento della banda BBD al rallentamento del clock, limiti
MN3007/MN3101, routing/dry/tap/trails, stato/APVTS/MIDI e callback con blocchi
variabili e cambi di oversampling. Sample rate: 44,1/48/88,2/96/192 kHz.
Il controllo allocazioni CRT è attivo nella build Debug, non nella Release.
Questi test non certificano spettro, assenza di aliasing, fedeltà sonora,
assenza di race in ogni host o prestazioni CPU live.
