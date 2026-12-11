# JAM Pedals ZENOTRON — Chip e coefficienti DSP

## Specifica tecnica per emulazione VST3/AU

**Stato:** documento di progettazione preliminare. I componenti dei pedali standalone sono riferimenti per la modellazione; la distinta componenti dello Zenotron non è verificata. I coefficienti proposti sono valori iniziali di emulazione, non dati proprietari originali.

**Decisione di progetto aggiornata:** per WaterFall l'utente ha scelto **Xvive MN3007 + MN3101** al posto del riferimento MN3207. Il datasheet Xvive conferma 1024 stadi e clock 10–100 kHz; il datasheet MN3101 conferma due fasi e divisione per due della frequenza dell'oscillatore. La scelta non certifica la BOM dello Zenotron. Implementazione e differenze rispetto ai valori preliminari: [modelli DSP](../docs/DSP_MODELS.md).

## 1. Identificazione dei chip

L'architettura di riferimento comprende TubeDreamer, WaterFall e Delay Llama, con percorso audio analogico e gestione stereo. Un circuito analogico non possiede coefficienti DSP originali da estrarre: questi devono essere derivati dalla modellazione e calibrati mediante misure.

| Modulo | Chip di riferimento | Tecnologia | Stato per Zenotron |
|---|---|---|---|
| TubeDreamer | JRC4558D | Dual operational amplifier | Da confermare sul PCB |
| TubeDreamer clipping | 3 diodi | Clipping asimmetrico | Da verificare |
| WaterFall | Xvive MN3007 | BBD 1024 stadi | Riferimento scelto dall'utente; PCB Zenotron non verificato |
| Delay Llama | MN3205 o equivalente | BBD 4096 stadi | Da confermare sul PCB |
| WaterFall clock driver | MN3101 | Generatore a due fasi, clock = oscillatore / 2 | Riferimento scelto dall'utente; compatibilità circuitale reale da verificare |
| Compander | NE570 / NE571 / SA571 | Compressione ed espansione | Ipotesi |
| Controller | Non identificato | Controllo digitale | Sconosciuto |

JRC4558D e MN3205 restano riferimenti preliminari. Xvive MN3007/MN3101 è una scelta esplicita di modellazione. Nessuna di queste sigle è stata verificata sul PCB dello Zenotron; il driver del Delay Llama resta da identificare.

## 2. TubeDreamer — Modellazione DSP

### JRC4558D: parametri nominali indicativi

| Parametro | Valore |
|---|---:|
| Open-loop gain | 100 dB |
| Gain bandwidth product | 3 MHz |
| Slew rate | 1 V/µs |
| Input impedance | 5 MΩ |
| Oversampling consigliato | 8× |
| Oversampling HQ | 16× |
| Clipping | Asimmetrico |
| Modellazione | WDF / Nonlinear State Space |

### Parametri DSP iniziali proposti

| Parametro | Valore |
|---|---:|
| Input high-pass | 20 Hz |
| Traditional drive HPF | 720 Hz |
| Full drive HPF | 30 Hz |
| Post-clipping LPF | 5.5 kHz |
| Gain minimo | 1× |
| Gain massimo | 100× |
| High Gain multiplier | 2× |
| Diode forward voltage | 0.65 V |
| Saturation current Is | 2.52 nA |
| Ideality factor n | 1.73 |
| Thermal voltage VT | 25.85 mV |
| Clipping positivo | 1 diodo |
| Clipping negativo | 2 diodi |
| DC blocker | 5 Hz |

Equazione di Shockley:

```math
I_D = I_S (e^{V_D/(nV_T)} - 1)
```

Preferire la simulazione della rete di feedback e dei diodi tramite WDF o nonlinear state space, con soluzione numerica Newton-Raphson. Una semplice funzione `tanh()` può servire come prototipo, ma non riproduce integralmente le interazioni circuitali. La tensione diretta indicata è orientativa e dipende dalla corrente e dalla temperatura.

## 3. WaterFall — Modellazione Xvive MN3007 + MN3101

| Parametro | Specifica / valore proposto |
|---|---:|
| BBD stages | 1024 |
| Clock minimo nominale | 10 kHz |
| Clock massimo nominale | 100 kHz |
| Delay teorico minimo | 5.12 ms |
| Delay teorico massimo | 51.2 ms |
| Delay centrale DSP | 12 ms |
| LFO minimo | 0.05 Hz |
| LFO massimo | 10 Hz |
| Modulation depth | 0–10 ms |
| Pre-BBD LPF | 8 kHz |
| Post-BBD LPF | 6.5 kHz |
| Interpolazione | Cubic Hermite |
| LFO stereo phase | 0° / 180° |
| Forme d'onda | Sine / Triangle / Random |

Tempo di ritardo, adottando la convenzione di clock BBD a due fasi:

```math
T_d = N/(2f_{clock})
```

Per MN3101: `f_clock = f_osc / 2`. Il range BBD 10–100 kHz corrisponde quindi a 20–200 kHz dell'oscillatore; non confondere frequenza di fase e frequenza dell'oscillatore. Il circuito applicativo nel datasheet Xvive MN3007 impiega MN3101. I livelli di alimentazione e VGG non sono quelli del precedente MN3207 a bassa tensione: il datasheet Xvive caratterizza MN3007 a VDD = −15 V e VGG = −14 V. Questi non sono valori misurati nello Zenotron.

Fenomeni da simulare:

- Perdita progressiva delle alte frequenze.
- Banda passante dipendente dal clock.
- Distorsione analogica del BBD.
- Rumore elettronico e clock leakage.
- Modulazione della velocità di clock.
- Interazioni tra i canali stereo.
- Random pitch modulation.

Questi elementi differenziano un modello BBD da un chorus digitale convenzionale. Limitare la modulazione per evitare ritardi fuori dall'intervallo fisico prescelto.

## 4. Delay Llama — Modellazione MN3205

Architettura di riferimento: due linee di ritardo indipendenti, fino a 600 ms ciascuna (dato da verificare sulla specifica hardware).

| Parametro | Specifica / valore proposto |
|---|---:|
| BBD stages per chip | 4096 |
| Chip per canale | Da determinare |
| Delay massimo | 600 ms |
| Canali indipendenti | 2 |
| Feedback massimo DSP | 1.15 |
| Pre-emphasis | +6 dB |
| Input LPF | 6 kHz |
| Feedback LPF | 3.5 kHz |
| Feedback HPF | 80 Hz |
| Output LPF | 5 kHz |
| LFO rate | 0.05–10 Hz |
| Compander ratio | 2:1 / 1:2 |
| Interpolazione | Cubic Hermite |
| Saturazione | Nonlinear BBD model |
| Self-oscillation | Supportata |

Il feedback superiore all'unità richiede saturazione e controllo della stabilità per evitare crescita incontrollata del segnale.

### Numero di stadi BBD

| Chip MN3205 per canale | Stadi totali | Clock necessario per 600 ms |
|---:|---:|---:|
| 1 | 4096 | 3.41 kHz |
| 2 | 8192 | 6.83 kHz |
| 3 | 12288 | 10.24 kHz |
| 4 | 16384 | 13.65 kHz |

Tre chip per canale rappresentano una configurazione teoricamente plausibile assumendo un clock minimo nominale di 10 kHz. Non costituiscono una identificazione hardware verificata.

## 5. Calcolo dei coefficienti dei filtri DSP

Calcolare i coefficienti dinamicamente in funzione della frequenza di campionamento, del controllo Filter e della frequenza del clock virtuale.

Filtro passa-basso del primo ordine (matched pole):

```math
a = e^{-2\pi f_c/f_s}
```

```math
y[n] = (1-a)x[n] + ay[n-1]
```

Coefficienti a 48 kHz, ricalcolati secondo la formula:

| Filtro | Cutoff | a | 1-a |
|---|---:|---:|---:|
| Input LPF | 8 kHz | 0.350920 | 0.649080 |
| Chorus LPF | 6.5 kHz | 0.427053 | 0.572947 |
| Delay LPF | 5 kHz | 0.519703 | 0.480297 |
| Feedback LPF | 3.5 kHz | 0.632453 | 0.367547 |

La formula realizza un polo esponenziale; il cutoff digitale effettivo non coincide necessariamente esattamente con il parametro fc. Per i filtri controllabili dall'utente utilizzare preferibilmente filtri TPT (Topology Preserving Transform), adatti alla modulazione in tempo reale.

## 6. Repository open source utili

| Repository | Utilizzo |
|---|---|
| [chowdsp_wdf](https://github.com/Chowdhury-DSP/chowdsp_wdf) | Wave Digital Filters |
| [chowdsp_utils](https://github.com/Chowdhury-DSP/chowdsp_utils) | Utility DSP e filtri |
| [RTNeural](https://github.com/jatinchowdhury18/RTNeural) | Modellazione neurale real-time |
| [Neural Amp Modeler Core](https://github.com/sdatkinson/NeuralAmpModelerCore) | Modellazione non lineare |
| [JUCE](https://github.com/juce-framework/JUCE) | Framework VST3/AU |
| [VCV Rack](https://github.com/VCVRack/Rack) | Riferimenti algoritmi DSP |

Verificare licenze e compatibilità prima di integrare codice nel prodotto.

## 7. Architettura DSP consigliata

| Componente | Tecnologia |
|---|---|
| TubeDreamer | Wave Digital Filters |
| JRC4558D | Nonlinear op-amp model |
| Diode clipping | Shockley + Newton-Raphson |
| Filter sweep | TPT State Variable Filter |
| WaterFall | Physical BBD modelling |
| Delay Llama | Variable-clock BBD modelling |
| Compander | Dynamic envelope model |
| Stereo routing | Dual independent processing |
| Oversampling | 2× / 4× / 8× / 16× |
| Noise modelling | Band-limited stochastic generator |
| Parameter smoothing | Sample-accurate |
| Internal precision | Float64 |
| Audio interface | Float32 / Float64 |
| Sample rate | 44.1–192 kHz |

## 8. Disponibilità delle informazioni

| Informazione | Stato |
|---|---|
| Architettura generale e percorso analogico | Riportati nella precedente analisi; da verificare sulle fonti primarie |
| Funzioni dei tre moduli | Riferimento progettuale |
| Chip dei pedali standalone | Riportati nelle fonti di riferimento |
| Chip specifici Zenotron | Da verificare |
| Schemi elettrici | Non reperiti nella precedente analisi |
| Distinta componenti (BOM) | Non reperita |
| Fotografie PCB ad alta risoluzione | Non reperite |
| Valori resistenze e condensatori | Sconosciuti |
| Curve di risposta in frequenza | Da misurare |
| Curve di distorsione armonica | Da misurare |
| Coefficienti DSP originali | Non applicabili al percorso analogico |
| Coefficienti DSP di emulazione | Da sviluppare e calibrare |

## 9. Strategia di implementazione

Adottare una modellazione ibrida white-box/grey-box: simulazione circuitale per TubeDreamer, simulazione fisica dei BBD per WaterFall e Delay Llama, seguita da misurazioni dell'hardware originale. Mantenere i parametri di calibrazione separati dal codice DSP affinché OpenCode possa aggiornare i valori senza modificare l'architettura degli algoritmi.

Non trattare i valori preliminari come specifiche hardware definitive. Verificare i datasheet dei chip effettivamente utilizzati, gli schemi, le fotografie del PCB e le misurazioni prima della calibrazione finale.

## 10. Fonti di riferimento della precedente analisi

- [JAM Pedals WaterFall](https://jampedals.com/shop/waterfall/)
- [JAM Pedals Delay Llama](https://www.jampedals.com/products/delay-llama)
- [JAM Pedals](https://www.jampedals.com/)
- [Matrixsynth — Zenotron, Matt Johnson × JAM](https://www.matrixsynth.com/2026/12/they-built-zenotron-matt-johnson-x-jam.html)

La precedente analisi riportava il 10 dicembre 2026 come data di presentazione. Le fonti e tale data non sono state nuovamente verificate durante la creazione di questo file. I coefficienti numerici del filtro sono stati invece ricalcolati per correggere le approssimazioni della risposta precedente.
