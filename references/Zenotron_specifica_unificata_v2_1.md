# Documento di Progetto Software & Architettura DSP: JAM Pedals Zenotron VST3/AU Emulation (EXT)

**Versione Documento:** 2.0 (Extended & Hardware-Verified)  
**Data:** 11 Dicembre 2026  
**Target:** Plugin Audio VST3 / AU / Standalone (macOS & Windows)  
**Stack Tecnologico Consigliato:** C++20, JUCE Framework (v8+), CMake  
**Scopo:** Specifica tecnica completa e autosufficiente per l'avvio dello sviluppo tramite **openCode**.

---

## 1. Panoramica del Progetto e Specifiche Hardware di Riferimento

### 1.1 Obiettivo
Sviluppare una fedelissima emulazione digitale (Virtual Analog / Circuit Modeling) del multieffetto analogico true-stereo **JAM Pedals Zenotron** (progettato in collaborazione con Matt Johnson dei Jamiroquai). Il plugin deve riprodurre fedelmente:
* Il comportamento sonoro e le interazioni non lineari dei tre moduli analogici interni (**Tubedreamer**, **Waterfall**, **Delay Llama**).
* Il routing true-stereo, le modalità mono/stereo, le funzioni secondarie (combinazioni di footswitch), i trimmer interni e le due modalità dei pedali d'espressione.
* L'estetica e il layout fisico **da destra a sinistra** dell'hardware originale, arricchiti da funzionalità DAW moderne (Preset Manager, Host Sync, MIDI Learn, pannello Utility/Trimmers).

### 1.2 Specifiche Elettriche e Hardware Originali
* **Percorso del Segnale:** Completamente analogico, True-Stereo (due motori effetto indipendenti per ciascuno dei 3 blocchi).
* **Ordine degli Effetti (fisicamente da Destra a Sinistra sul pannello):** `INPUT` $\rightarrow$ **Tubedreamer** $\rightarrow$ **Waterfall** $\rightarrow$ **Delay Llama** $\rightarrow$ `OUTPUT`.
* **Bypass:** Indipendente per ciascun effetto.
* **Ingressi Audio:** 2 combo XLR / ¼" TRS (`LEFT (MONO)`, `RIGHT`).
* **Uscite Audio:** 2 XLR bilanciate + 2 ¼" TRS/TS con selettore `BAL / UNBAL` (le uscite XLR restano sempre bilanciate).
* **Impedenze di Riferimento:** Ingresso `1 MΩ` (Unbalanced TS High-Z) / `50 kΩ` (Balanced TRS/XLR); Uscita `200 Ω`.
* **Attenuazione Ingresso (`LEVEL MATCH`):** `0 dB`, `-10 dB`, `-18 dB` (indipendente da `BAL/UNBAL`, per gestire strumenti, tastiere/synth e segnali di linea da studio).
* **Alimentazione Hardware:** `12 V DC` center-positive, `450 mA` (riferimento per headroom interno).
* **Ingressi Expression:** 2 ingressi TRS passivi (`EXP WF` e `EXP DL`, compatibili con potenziometri fino a `100 kΩ`).
* **Dimensioni Fisiche:** $311 \times 173 \times 76\text{ mm}$, peso $1513\text{ g}$.

---

## 2. Architettura Generale del Sistema e Signal Flow

### 2.1 Diagramma a Blocchi del Flusso Audio (Signal Chain)

```text
[IN L/R] ──► [LEVEL MATCH (0 / -10 / -18 dB)] ──► [INPUT ROUTING: STEREO / MONO (L->L&R)]
                                                              │
         ┌────────────────────────────────────────────────────┘
         ▼
┌───────────────────────────────────────────────────────────────────────────────────┐
│ MODULO 1: TUBEDREAMER (True-Stereo Overdrive + Filter Mod | Oversampling 4x/8x)   │
│  ├─► Dry Path (Full-Range, non influenzato da Voicing/Filter) ─────────────────┐  │
│  └─► Wet Path (L & R):                                                         │  │
│       [Voicing HPF: Full/Trad] ─► [Gain + HG Boost (Trimmer HG L/R)]           │  │
│       ─► [Asymmetric Clipper] ─► [Tone Filter / Resonant LFO Filter Mod] ──────┼─► [MIX] ─► [LEVEL]
└───────────────────────────────────────────────────────────────────────────────────┘
         │
         ▼
┌───────────────────────────────────────────────────────────────────────────────────┐
│ MODULO 2: WATERFALL (True-Stereo BBD Chorus / Vibrato)                            │
│  ├─► Dry Path ─────────────────────────────────────────────────────────────────┐  │
│  └─► Wet Path (L & R): [Compander In] ─► [BBD L/R (Phase: Ø / DW / 0°)]        │  │
│       ─► [Compander Out] ─► [Tone Filter] ─────────────────────────────────────┼─► [MIX] ─► [WF Out Level]
│       *(In modalità DW: LEFT = Wet, RIGHT = Dry)*                              │
└───────────────────────────────────────────────────────────────────────────────────┘
         │
         ▼
┌───────────────────────────────────────────────────────────────────────────────────┐
│ MODULO 3: DELAY LLAMA (Dual Independent BBD Delay L/R <= 600ms)                   │
│  ├─► Dry Path (Mute per canale L / LR / R se Kill-Dry attivo e DL ON) ─────────┐  │
│  └─► Wet Path L & R (Indipendenti):                                            │  │
│       [In] ─► (+) ─► [Modulated BBD Line (<=600ms)] ─► [Shared Tone Filter] ───┼─► [LEVEL L/R]
│                ▲                                              │                │  │
│                └──── [Soft Limiter + Repeats (+Trimmer/Hold)] ◄┘               │  │
│       *(DL LEFT ROUTING: L = solo Delay L su Out L; L+R = Delay L+R su Out L)* │  │
└───────────────────────────────────────────────────────────────────────────────────┘
         │
         ▼
[Output Trim & Soft Clipper di Sicurezza] ──► [OUT L/R]
```

### 2.2 Gestione Sample Rate, Oversampling e Real-Time Safety
* **Sample Rate Supportati:** `44.1 kHz`, `48 kHz`, `88.2 kHz`, `96 kHz`, `192 kHz`.
* **Oversampling Modulo 1 (Tubedreamer):** Configurabile dall'utente (`2x`, `4x`, `8x`; default `4x` a 44.1/48 kHz, `2x` a 88.2/96 kHz) tramite `juce::dsp::Oversampling` per eliminare l'aliasing dello stadio di clipping asimmetrico.
* **Interpolazione Linee BBD (Waterfall & Delay Llama):** Elaborazione al sample rate nativo con interpolazione polinomiale (Hermite cubica o Lagrange 4° ordine) per riprodurre la variazione continua del clock analogico.
* **Vincoli Audio Thread:**
  * Zero allocazioni dinamiche in `processBlock()`. Pre-allocare tutti i buffer in `prepareToPlay()` (es. $192\text{ kHz} \times 0.65\text{ s} \approx 124.800\text{ campioni}$ per ciascuna linea di ritardo).
  * Comunicazione GUI $\leftrightarrow$ Audio rigorosamente lock-free (`std::atomic` / APVTS).
  * `juce::ScopedNoDenormals` all'inizio di `processBlock()`.

---

## 3. Specifiche Matematiche, Comportamentali e DSP dei Moduli

### 3.1 Stadio di Ingresso e Routing Posteriore
1. **Level Match (`global_in_pad`):**
   * `0 dB`: $G_{in} = 1.0$
   * `-10 dB`: $G_{in} = 10^{-10/20} \approx 0.3162$
   * `-18 dB`: $G_{in} = 10^{-18/20} \approx 0.1259$
   * *Nota hardware:* Con tutti e 3 gli effetti in bypass, il plugin non altera il livello di uscita (unità di guadagno).
2. **Input Routing (`global_in_mode`):**
   * `STEREO`: Canali L e R elaborati discretamente.
   * `MONO`: Il segnale `LEFT (MONO)` alimenta entrambi i percorsi interni L e R (in ambiente DAW fornire anche opzione `MONO (L+R Sum)` per comodità).
3. **Headroom Analogico:** Modellazione della tensione operativa interna a `12 V DC` (con leggera saturazione morbida oltre $+14\text{ dBu}$).

---

### 3.2 Modulo 1: Tubedreamer (Stereo Overdrive + Filter Modulation)
Derivato dal circuito Tube Screamer modificato da JAM Pedals (clipping asimmetrico al silicio, doppio stadio true-stereo, mix parallelo e filtro risonante modulato).

1. **Voicing (`td_voicing` - Salvato in memoria hardware):**
   * `Full` *(Factory Default)*: Overdrive sull'intera gamma di frequenze (HPF pre-clipping a $f_c \approx 120 - 180\text{ Hz}$), ideale per Rhodes, synth e basso.
   * `Traditional`: Riduce le basse frequenze in ingresso all'overdrive (HPF pre-clipping a $f_c \approx 720\text{ Hz}$), tipico voicing mid-focused da chitarra.
   * **Regola critica:** Il percorso **Dry** rimane sempre full-range in entrambe le modalità.
2. **Stadio di Guadagno, High Gain e Trimmer Interni:**
   * **Gain (`G`):** Guadagno nell'anello di retroazione da $+12\text{ dB}$ a $+42\text{ dB}$.
   * **High Gain (`HG/F` short press):** Inserisce un secondo livello di saturazione (boost pre-clipping $+14\text{ dB}$).
   * **Trimmer Interni `HG L` / `HG R`:** Regolano indipendentemente il livello di uscita del canale L e del canale R *quando High Gain è attivo* (range $-6\text{ dB}$ a $+6\text{ dB}$ rispetto al bilanciamento nominale).
   * **Clipping Asimmetrico:** Funzione di trasferimento non lineare (es. modello WDF di diodi 2+1 al silicio o approssimazione analitica):
     $$f(x) = \begin{cases} \frac{\tanh(\alpha_+ x)}{\alpha_+} & \text{se } x \ge 0 \\ \frac{\tanh(\alpha_- x)}{\alpha_-} & \text{se } x < 0 \end{cases}$$
     con $\alpha_+ \neq \alpha_-$ (es. $\alpha_+ = 1.0$, $\alpha_- = 1.65$) per generare armoniche pari e dispari.
3. **Filtro Tono (`F`) e Filter Modulation (`HG/F` hold):**
   * Agisce **esclusivamente sul segnale overdriven (Wet)**; il segnale Dry non è mai influenzato.
   * **Quando Filter Mod = OFF:** La manopola `F` (Filter) controlla un filtro passa-basso di tono sulle alte frequenze del segnale distorto ($f_c \in [800\text{ Hz}, 12\text{ kHz}]$).
   * **Quando Filter Mod = ON (LED viola su hardware):** La sezione diventa uno sweep risonante (effetto tremolo-filter / auto-wah):
     * Filtro a variabile di stato (SVF) passa-basso risonante.
     * **`F` (Filter):** Imposta la posizione/frequenza base del filtro ($f_0 \in [250\text{ Hz}, 2200\text{ Hz}]$).
     * **`D` (Depth):** Imposta l'escursione dello sweep attorno a $f_0$.
     * **`S` (Speed):** Imposta la velocità dell'LFO ($0.1\text{ Hz}$ – $10\text{ Hz}$).
     * **Resonance (`td_fmod_res` - Funzione secondaria hardware: Hold `TD` + gira `D`):** Controlla il fattore $Q$ del filtro ($Q \in [0.707, 6.0]$) per enfatizzare le frequenze attorno alla frequenza di taglio.
     $$f_c[n] = \text{clamp}\left(f_0 \cdot 2^{\text{Depth} \cdot \sin(2\pi \phi[n])},\; 120\text{ Hz},\; 14000\text{ Hz}\right)$$
4. **Mix (`M`) e Level (`L`):**
   * **`M` (Mix):** Miscela il segnale Dry full-range con il segnale overdriven/filtrato (da 0% a 100%).
   * **`L` (Level):** Volume complessivo della miscela Dry+Wet in uscita verso il Waterfall.

---

### 3.3 Modulo 2: Waterfall (Stereo BBD Chorus / Vibrato)
Due percorsi BBD analogici indipendenti (emulazione MN3207).

1. **Circuito BBD e Compander:**
   * **Compander (NE570):** Compressione 2:1 pre-BBD ed espansione 1:2 post-BBD.
   * **Anti-Aliasing / Ricostruzione:** LPF 4° ordine a $\approx 10.5\text{ kHz}$.
   * **Controllo `F` (Filter):** Filtro passa-basso post-BBD per regolare la brillantezza del segnale modulato ($1.5\text{ kHz}$ – $16\text{ kHz}$).
2. **Modalità Chorus (`C`) vs Vibrato (`V`) e comportamento di `MIX` (`M`):**
   * **Switch `C / V`:**
     * `C` (Chorus): Ritardo base e curva di profondità ottimizzati per chorus stereo classico.
     * `V` (Vibrato): Pitch modulation più pronunciata. **Importante (da manuale p. 11):** In modalità `V`, la manopola `MIX` *non* viene disabilitata! Per ottenere Vibrato puro, `MIX` va ruotato completamente in senso orario (`100%`). Impostazioni intermedie di `MIX` in modalità `V` miscelano il segnale dry producendo vari gradi di chorus.
3. **Forme d'Onda LFO (Selettore a 3 posizioni):**
   * **Top (`●` Sine):** Salita e discesa fluida.
   * **Middle (`▲` Triangle):** Salita e discesa lineare con inversioni nette.
   * **Bottom (`✳` Random):** Movimento di pitch irregolare stile registratore a cassette usurato dal sole (Sample & Hold filtrato passa-basso con smoothing proporzionale a `Speed`; con `Depth` moderato produce un wobble morbido).
4. **Modalità Stereo (Selettore a 3 posizioni - CRITICO):**
   * **Top (`Ø` Opposite):** Le modulazioni L e R si muovono in direzioni opposte (LFO sfasati di $180^\circ$).
   * **Middle (`DW` Dry/Wet):** Il canale `LEFT` trasporta il segnale **Wet**, il canale `RIGHT` trasporta il segnale **Dry**.
   * **Bottom (`0°` Linked):** Le modulazioni L e R si muovono nella stessa direzione (LFO in fase a $0^\circ$).
5. **Output Level Secondario (`wf_out_level`):**
   * Su hardware: Hold `WF` footswitch + gira `MIX` (valore salvato in memoria). Permette di compensare il volume tra effetto attivo e bypass ($-6\text{ dB}$ a $+6\text{ dB}$).
6. **Expression Control (`EXP WF`):**
   * Switch posteriore a 3 posizioni assegna il pedale `EXP WF` a:
     * **Top:** `DEPTH` (disattiva la manopola `D` mentre il pedale è connesso/attivo).
     * **Middle:** `SPEED` (disattiva la manopola `S`).
     * **Bottom:** `MIX` (disattiva la manopola `M`).

---

### 3.4 Modulo 3: Delay Llama (Doppio Delay Analogico BBD Indipendente)
Due linee di ritardo BBD analogiche indipendenti (L e R), fino a `600 ms` ciascuna.

1. **Controlli Indipendenti per Linea (`LEFT` e `RIGHT`):**
   * **`T` (Time L / R):** $20\text{ ms}$ – $600\text{ ms}$. Slew-rate analogico ($\tau_{slew} \approx 45\text{ ms}$) per generare pitch-shift fluido al cambio di tempo.
   * **`R` (Repeats L / R):** Feedback da `0%` fino ad auto-oscillazione controllata (`>100%`, limitato dolcemente da saturatore `tanh` nel loop).
   * **`L` (Level L / R):** Volume delle ripetizioni per ciascuna linea.
   * **`F` (Filter - Condiviso):** Filtro passa-basso sulle ripetizioni ($600\text{ Hz}$ – $6.5\text{ kHz}$), scurisce progressivamente ogni eco successivo nel loop di feedback.
   * **Rumore di Clock BBD:** Sottile rumore rosa filtrato ($-85\text{ dBFS}$) scalato in base al tempo di ritardo.
2. **Tap Tempo, Suddivisioni e Hold-for-Feedback:**
   * **Tap Tempo (`TAP` footswitch):** Premere **3 volte** per impostare un tempo condiviso per entrambe le linee (in VST aggiungere anche `DAW Host Sync`).
   * **Suddivisioni Indipendenti (`L` e `R`, selettori a 3 posizioni):**
     * **Top:** Ottavo (`1/8` = $0.5\times$ del tempo base).
     * **Middle:** Quarto (`1/4` = $1.0\times$).
     * **Bottom:** Ottavo Puntato (`1/8.` = $0.75\times$).
     * *Regola hardware:* Le suddivisioni si applicano **solo** al tempo impostato via Tap Tempo (o Host Sync). Con `EXP DL` disconnesso, muovere una manopola `TIME` riporta *quella specifica linea* in modalità manuale, mentre l'altra mantiene il tempo tappato.
   * **Hold `TAP` for More Feedback:** Tenendo premuto il footswitch `TAP`, il feedback aumenta temporaneamente per creare swell/auto-oscillazione momentanea; al rilascio torna al valore delle manopole `R`.
3. **Sezione Modulazione del Delay:**
   * **Selettore Linee (`L` / `LR` / `R`):** Applica la modulazione alla linea sinistra, a entrambe o alla destra.
   * **Attivazione (`D` Depth):** Ruotare `D` completamente in senso antiorario (`0%`) per **spegnere** la modulazione; sopra il minimo si attiva.
   * **Selettore Modalità (`VIB` / `PS` / `RND`):**
     * **`VIB` (Vibrato):** `D` regola la profondità della modulazione sinusoidale; `S` regola la velocità ($0.1\text{ Hz}$ – $8\text{ Hz}$).
     * **`PS` (Pitch Shift):** `D` funge solo da **On/Off** (non varia l'intensità); `S` seleziona uno dei **3 pattern ritmici di pitch-shift** (indicati dai 3 punti attorno alla manopola `S` sul pannello: sinistra, centro, destra).
     * **`RND` (Random):** `D` funge solo da **On/Off**; `S` è **inattivo**. Varia i tempi di ritardo in modo imprevedibile.
4. **Routing, Trails e Kill Dry:**
   * **`DL LEFT ROUTING` (Switch posteriore `L` / `L+R`):**
     * `L`: Invia solo la linea Left a `LEFT OUT`.
     * `L+R`: Invia **entrambe** le linee di ritardo (`Left + Right`) a `LEFT OUT` (senza sommare in mono il resto del segnale stereo; pensato per rig mono-to-mono che mantengono l'incastro ritmico dei due delay).
   * **`Trails` (ON / OFF - Factory: ON):**
     * `ON`: Al bypass di `DL`, l'ingresso alle linee di ritardo si chiude ma le code continuano a decadere.
     * `OFF`: Le ripetizioni si interrompono immediatamente al bypass.
   * **`Kill Dry` (Selezionabile per `L`, `LR` o `R`):**
     * Rimuove il segnale diretto in ingresso al Delay Llama (incluso eventuale processing di TD e WF) dai percorsi selezionati mentre `DL` è attivo.
     * **Regola hardware critica:** Quando `DL` viene messo in bypass, il segnale diretto **ritorna** automaticamente (anche con Kill Dry attivo).
5. **Expression Control (`EXP DL`):**
   * Controlla entrambe le linee di ritardo contemporaneamente. Quando connesso/attivo, entrambe le manopole `TIME` sono disabilitate, mentre `TAP` rimane attivo.
   * **Due modalità di risposta (`dl_exp_mode`):**
     * `Continuous` *(Factory)*: Variazione fluida e continua del tempo di ritardo.
     * `Pitch Bend`: Pitch-bend temporaneo di circa **1 semitono** ($\approx \pm 5.95\%$ sul tempo di ritardo), come la pitch-wheel di un synth; al rilascio/ritorno riporta il tempo di ritardo al valore precedente.
6. **Trimmer Interni del Delay Llama:**
   * **`Repeats L` / `Repeats R`:** Regolano il guadagno massimo di feedback di ciascuna linea (per calibrare la soglia di auto-oscillazione).
   * **`Trails L` / `Trails R`:** Regolano la durata del decadimento delle code dopo il bypass quando `Trails` è attivo.

---

## 4. Mappa Completa dei Parametri (APVTS - AudioProcessorValueTreeState)

Tutti i parametri esposti alla DAW devono avere ID univoci, smoothing anti-zipper ($10-20\text{ ms}$) e supporto completo all'automazione.

### 4.1 Parametri Globali, Routing & Expression
| ID Parametro | Nome UI | Tipo | Range / Valori | Default | Note |
|---|---|---|---|---|---|
| `global_in_pad` | Level Match | Choice | `0 dB`, `-10 dB`, `-18 dB` | `0 dB` | Rear panel switch |
| `global_in_mode` | Input Routing | Choice | `Stereo`, `Mono (L)`, `Mono (L+R)` | `Stereo` | Rear panel switch |
| `global_out_trim` | Output Trim | Float | `-24.0` to `+12.0 dB` | `0.0 dB` | Utility DAW |
| `global_oversampling` | Oversampling | Choice | `2x`, `4x`, `8x` | `4x` | Solo Modulo 1 (TD) |
| `exp_wf_enable` | EXP WF Active | Bool | `Off`, `On` | `Off` | Simula connessione jack TRS |
| `exp_wf_assign` | EXP WF Assign | Choice | `Depth`, `Speed`, `Mix` | `Speed` | Rear panel 3-way switch |
| `exp_wf_value` | EXP WF Pedal | Float | `0.0%` to `100.0%` | `0.0%` | Mappabile MIDI CC |
| `exp_dl_enable` | EXP DL Active | Bool | `Off`, `On` | `Off` | Disattiva knob Time L/R se ON |
| `exp_dl_mode` | EXP DL Mode | Choice | `Continuous`, `Pitch Bend` | `Continuous` | Saved setting hardware |
| `exp_dl_value` | EXP DL Pedal | Float | `0.0%` to `100.0%` | `0.0%` | Mappabile MIDI CC |

### 4.2 Parametri Modulo 1 — Tubedreamer
| ID Parametro | Nome UI | Tipo | Range / Valori | Default | Note |
|---|---|---|---|---|---|
| `td_active` | TD Active | Bool | `Off`, `On` | `Off` | Footswitch `TD` |
| `td_high_gain` | TD High Gain | Bool | `Off`, `On` | `Off` | Footswitch `HG/F` (short) |
| `td_fmod_active` | TD Filter Mod | Bool | `Off`, `On` | `Off` | Footswitch `HG/F` (hold) |
| `td_voicing` | TD Voicing | Choice | `Full`, `Traditional` | `Full` | Saved setting (TD+HG/F hold) |
| `td_gain` | TD Gain (G) | Float | `0.0%` to `100.0%` | `35.0%` | Curva logaritmica |
| `td_level` | TD Level (L) | Float | `0.0%` to `100.0%` | `50.0%` | Curva logaritmica |
| `td_filter` | TD Filter (F) | Float | `0.0%` to `100.0%` | `50.0%` | Tone (Mod OFF) / Pos (Mod ON) |
| `td_mix` | TD Mix (M) | Float | `0.0%` to `100.0%` | `100.0%` | Blend Dry/Wet |
| `td_fmod_depth` | TD Depth (D) | Float | `0.0%` to `100.0%` | `50.0%` | Sweep range |
| `td_fmod_speed` | TD Speed (S) | Float | `0.1 Hz` to `10.0 Hz` | `1.5 Hz` | Curva esponenziale |
| `td_fmod_res` | TD Resonance | Float | `0.0%` to `100.0%` | `35.0%` | Secondary (Hold TD + D) |
| `td_trim_hg_l` | Trim HG Left | Float | `-6.0` to `+6.0 dB` | `0.0 dB` | Internal Trimmer |
| `td_trim_hg_r` | Trim HG Right | Float | `-6.0` to `+6.0 dB` | `0.0 dB` | Internal Trimmer |

### 4.3 Parametri Modulo 2 — Waterfall
| ID Parametro | Nome UI | Tipo | Range / Valori | Default | Note |
|---|---|---|---|---|---|
| `wf_active` | WF Active | Bool | `Off`, `On` | `Off` | Footswitch `WF` |
| `wf_wave` | WF Waveform | Choice | `Sine`, `Triangle`, `Random` | `Sine` | 3-way toggle (Top/Mid/Bot) |
| `wf_mode` | WF Mode | Choice | `Chorus (C)`, `Vibrato (V)` | `Chorus (C)` | 2-way toggle |
| `wf_stereo_mode` | WF Stereo Mode | Choice | `Opposite (Ø)`, `Dry/Wet (DW)`, `Linked (0°)` | `Opposite (Ø)` | 3-way toggle |
| `wf_depth` | WF Depth (D) | Float | `0.0%` to `100.0%` | `45.0%` | Pitch movement |
| `wf_speed` | WF Speed (S) | Float | `0.08 Hz` to `14.0 Hz` | `0.8 Hz` | Curva esponenziale |
| `wf_filter` | WF Filter (F) | Float | `1.5 kHz` to `16.0 kHz` | `10.0 kHz` | Esponenziale |
| `wf_mix` | WF Mix (M) | Float | `0.0%` to `100.0%` | `50.0%` | Attivo anche in V mode |
| `wf_out_level` | WF Out Level | Float | `-6.0` to `+6.0 dB` | `0.0 dB` | Secondary (Hold WF + M) |

### 4.4 Parametri Modulo 3 — Delay Llama
| ID Parametro | Nome UI | Tipo | Range / Valori | Default | Note |
|---|---|---|---|---|---|
| `dl_active` | DL Active | Bool | `Off`, `On` | `Off` | Footswitch `DL` |
| `dl_tap_trigger` | DL Tap Tempo | Trigger | Momentary | `0` | Footswitch `TAP` (3 tap) |
| `dl_tap_hold_fb` | DL Hold Feedback | Bool | `Off`, `On` | `Off` | Hold `TAP` boost feedback |
| `dl_sync_host` | DL DAW Sync | Bool | `Free`, `DAW Sync` | `Free` | Utility DAW |
| `dl_sub_l` | DL Subdiv L | Choice | `1/8`, `1/4`, `1/8.` | `1/4` | 3-way toggle (Top/Mid/Bot) |
| `dl_sub_r` | DL Subdiv R | Choice | `1/8`, `1/4`, `1/8.` | `1/8.` | 3-way toggle (Top/Mid/Bot) |
| `dl_time_l` | DL Time L (T) | Float | `20 ms` to `600 ms` | `320 ms` | Esponenziale |
| `dl_time_r` | DL Time R (T) | Float | `20 ms` to `600 ms` | `480 ms` | Esponenziale |
| `dl_repeats_l` | DL Repeats L (R) | Float | `0.0%` to `115.0%` | `35.0%` | Lineare (>100% auto-osc) |
| `dl_repeats_r` | DL Repeats R (R) | Float | `0.0%` to `115.0%` | `35.0%` | Lineare (>100% auto-osc) |
| `dl_level_l` | DL Level L (L) | Float | `0.0%` to `100.0%` | `50.0%` | Logaritmica |
| `dl_level_r` | DL Level R (L) | Float | `0.0%` to `100.0%` | `50.0%` | Logaritmica |
| `dl_filter` | DL Filter (F) | Float | `600 Hz` to `6500 Hz` | `3200 Hz` | Esponenziale (condiviso) |
| `dl_mod_type` | DL Mod Type | Choice | `VIB`, `PS`, `RND` | `VIB` | 3-way toggle |
| `dl_mod_routing` | DL Mod Routing | Choice | `L`, `LR`, `R` | `LR` | 3-way toggle |
| `dl_mod_depth` | DL Mod Depth (D) | Float | `0.0%` to `100.0%` | `0.0%` | 0% = OFF; On/Off in PS/RND |
| `dl_mod_speed` | DL Mod Speed (S) | Float | `0.0%` to `100.0%` | `30.0%` | Rate (VIB), 3 Pattern (PS) |
| `dl_left_routing` | DL Left Routing | Choice | `L`, `L+R` | `L` | Rear panel switch |
| `dl_trails` | DL Trails | Bool | `Off`, `On` | `On` | Saved setting hardware |
| `dl_kill_dry` | DL Kill Dry | Choice | `Off`, `L`, `LR`, `R` | `Off` | Non salvato su hardware |
| `dl_trim_rep_l` | Trim Repeats L | Float | `0.8` to `1.2` | `1.0` | Internal Trimmer |
| `dl_trim_rep_r` | Trim Repeats R | Float | `0.8` to `1.2` | `1.0` | Internal Trimmer |
| `dl_trim_trails_l` | Trim Trails L | Float | `0.5` to `1.5` | `1.0` | Internal Trimmer |
| `dl_trim_trails_r` | Trim Trails R | Float | `0.5` to `1.5` | `1.0` | Internal Trimmer |

---

## 5. Design dell'Interfaccia Utente (GUI) — Fedeltà all'Hardware

### 5.1 Estetica e Palette Cromatica (dalla foto dell'outboard fornita)
* **Dimensioni Finestra:** `1200 x 720 px` (ridimensionabile 75%–150% con aspect ratio fisso), comprensiva di barra Utility superiore (`60 px`).
* **Fianchetti Laterali:** Legno chiaro naturale (stile acero/betulla) sui bordi sinistro e destro.
* **Chassis e Grafica:** Sfondo blu notte (`#121A2C`) con illustrazione spaziale retro-futuristica: astronauta/robot bianco-viola-turchese con fiamme del jetpack sovrapposto tra la zona Waterfall e Tubedreamer, pianeta con anelli in basso a sinistra, stelle stilizzate e logo `JAM` in alto a destra.
* **Manopole:** Manopole vintage smerlate color crema/avorio con tacca indicatrice scura.

### 5.2 Disposizione Esatta delle 3 Sezioni (da SINISTRA a DESTRA sul pannello)
> **Nota per gli sviluppatori:** Il segnale scorre **da Destra a Sinistra** (come nei pedali chitarristici), quindi il **Delay Llama è a sinistra**, il **Waterfall al centro** e il **Tubedreamer a destra**.

1. **Sezione Sinistra — DELAY LLAMA:**
   * **Area Viola (in alto a sinistra):** 2 toggle switch `L` e `R` con icone musicali (`1/8`, `1/4`, `1/8.`) + manopola `F` (Filter).
   * **Area Crema (in alto a destra della sezione DL):** 2 toggle switch `VIB/PS/RND` e `L/LR/R` + manopole `D` (Depth) e `S` (Speed, con i 3 punti cardinali di riferimento per i pattern PS).
   * **Due Barre Orizzontali Turchesi (in basso):**
     * Riga superiore `LEFT`: manopole `T`, `R`, `L`.
     * Riga inferiore `RIGHT`: manopole `T`, `R`, `L`.
2. **Sezione Centrale — WATERFALL (Sfondo Viola `#9A3D8A`):**
   * **Riga superiore:** 3 toggle switch: Waveform (`● / ▲ / ✳`), Mode (`C / V`), Stereo (`Ø / DW / 0°`).
   * **Griglia 2x2 manopole:** Riga superiore `D`, `S`; Riga inferiore `F`, `M`.
3. **Sezione Destra — TUBEDREAMER (Sfondo Turchese `#45B8C8`):**
   * Logo `JAM` in alto a destra.
   * **Griglia 2x3 manopole:**
     * Riga 1: `L` (Level), `G` (Gain).
     * Riga 2: `F` (Filter), `M` (Mix).
     * Riga 3: `D` (Depth, etichetta viola), `S` (Speed, etichetta viola).
4. **Fascia Inferiore — FOOTSWITCHES (Sfondo Blu Notte):**
   * 5 footswitch cromati con LED dedicato sopra ciascuno, da sinistra a destra:
     1. `TAP` (LED lampeggiante a tempo; click ripetuto = tap tempo, click prolungato = boost feedback).
     2. `DL` (LED blu/viola se Kill Dry attivo).
     3. `WF` (LED pulsante alla velocità dell'LFO).
     4. `HG/F` (click breve = High Gain; click prolungato o tasto destro/pulsante dedicato = Filter Mod, LED viola).
     5. `TD` (Bypass Tubedreamer).

### 5.3 Barra Superiore (Utility Header) e Pannello "Rear / Internal Trimmers"
* **Utility Header:** Preset Browser (Save/Load/A-B/Factory), `Level Match`, `Input Routing`, `DAW Sync`, `Oversampling`, Meter I/O con Clip LED, pulsante **Rear & Trimmers Drawer** (apre un cassetto a scomparsa con: `TD Voicing`, `TD Resonance`, `WF Output Level`, `DL Left Routing`, `DL Trails`, `DL Kill Dry`, controlli `EXP WF`/`EXP DL` con `MIDI Learn`, e i 6 trimmer interni `HG L/R`, `Repeats L/R`, `Trails L/R`).

---

## 6. Architettura Software (C++20 / JUCE)

### 6.1 Struttura delle Directory

```text
ZenotronVST/
├── CMakeLists.txt
├── assets/
│   ├── fonts/
│   ├── graphics/               # SVG/PNG pannello, astronauta, pianeta, manopole, fianchetti legno
│   └── presets/                # Factory presets (.xml / .json)
├── source/
│   ├── PluginProcessor.h / .cpp
│   ├── PluginEditor.h / .cpp
│   ├── dsp/
│   │   ├── InputStage.h / .cpp
│   │   ├── TubedreamerDSP.h / .cpp
│   │   ├── WaterfallDSP.h / .cpp
│   │   ├── DelayLlamaDSP.h / .cpp
│   │   └── utils/
│   │       ├── BBDLine.h               # Delay line Hermite + slew rate + clock noise
│   │       ├── Compander.h             # Simulazione NE570 (2:1 / 1:2)
│   │       ├── AsymmetricClipper.h     # Modello diodi asimmetrici
│   │       ├── SVFilter.h              # State Variable Filter risonante
│   │       └── MultiWaveLFO.h          # Sine, Triangle, Filtered Random, PS Patterns
│   ├── parameters/
│   │   ├── ParameterIDs.h
│   │   └── ParameterLayout.cpp
│   └── ui/
│       ├── ZenotronLookAndFeel.h / .cpp
│       ├── components/
│       │   ├── ScallopedKnob.h / .cpp
│       │   ├── ToggleSwitch.h / .cpp
│       │   ├── FootswitchWithLED.h / .cpp
│       │   ├── UtilityHeader.h / .cpp
│       │   └── RearTrimmersDrawer.h / .cpp
```

---

## 7. Roadmap di Sviluppo e Testing

1. **Fase 1 — Scaffolding & Core DSP (Settimane 1–2):** Setup CMake + JUCE 8, definizione completa `ParameterIDs.h` e `ParameterLayout.cpp`, implementazione di `InputStage`, `TubedreamerDSP` (con oversampling e Filter Mod), `WaterfallDSP` (con 3 modalità stereo `Ø/DW/0°` e compander) e `DelayLlamaDSP` (con dual-line, Tap/Subdiv, Hold-Feedback, PS patterns e Kill Dry).
2. **Fase 2 — Expression, Trimmers & State Management (Settimana 3):** Integrazione logica `EXP WF` / `EXP DL` (incl. Pitch Bend 1 semitono), trimmer interni, `DL Left Routing`, `Trails` e serializzazione preset.
3. **Fase 3 — GUI Hardware-Accurate (Settimane 4–5):** Realizzazione di `ZenotronLookAndFeel`, layout da destra a sinistra con grafica spaziale/fianchetti in legno, LED animati, supporto short/long press sui footswitch (`HG/F`, `TAP`) e cassetto `RearTrimmersDrawer`.
4. **Fase 4 — Validazione & Preset (Settimana 6):** Test con `pluginval` (strictness 10) e `auval`, profilazione CPU (<5% single core), test a 44.1–192 kHz e creazione di 30+ factory preset (Rhodes, Synth, Chitarra Funk, Send/Return Studio).


---

## 8. Integrazione della specifica v1.2 e registro delle decisioni

**Aggiornamento richiesto dall'utente:** il riferimento operativo Waterfall diventa **Xvive MN3007 + MN3101** (1024 stadi, clock BBD 10–100 kHz, ritardo teorico 5,12–51,2 ms, oscillatore MN3101 a frequenza doppia del clock). Questa decisione supera i precedenti riferimenti MN3207, conservati sotto come storico. Non certifica la BOM Zenotron. La calibrazione iniziale usa un centro di 12 ms per rispettare i limiti anche durante la modulazione; gli ID APVTS della sezione 4 non cambiano. Dettagli e limiti dell'implementazione in [docs/DSP_MODELS.md](../docs/DSP_MODELS.md).

Questa sezione integra nella v2.0 i dettagli espliciti della v1.2 e rende visibili le divergenze. La **mappa APVTS della sezione 4 (v2.0)** è la base per una nuova implementazione. I valori divergenti della v1.2 restano documentati qui e nell'appendice integrale; non sono da cambiare silenziosamente in un progetto o preset già esistente. Prima di fissare un comportamento DSP o un fatto sull'hardware, distinguere le specifiche documentate dalle ipotesi di modellazione: la sigla dei chip dello Zenotron non è attestata dai due testi.

### 8.1 Dettagli tecnici da conservare

* **Ambito d'uso:** il progetto nasce per tastiere e sintetizzatori e si estende a chitarra, basso e insert/mandate da studio. Il livello di ingresso e l'headroom vanno valutati su tutte queste sorgenti.
* **Modelli di riferimento, non identificazione dei componenti reali:** Tubedreamer con op-amp in stile JRC4558 e clipping asimmetrico a diodi al silicio; Waterfall con BBD in stile MN3207 da 1024 stadi; compander in stile NE570/SA571, rapporto 2:1 prima del BBD e 1:2 dopo; Delay Llama con comportamento modellabile in stile MN3005/MN3205. La v1.2 indica per il Waterfall filtri anti-aliasing e di ricostruzione intorno a 10–11 kHz, ritardo nominale indicativo di 4–6 ms, saturazione morbida e rumore di clock. Sono punti di partenza DSP da calibrare, non specifiche hardware verificate.
* **Tubedreamer:** voicing Full e Traditional applicati al ramo wet, con ramo dry a banda piena. La v1.2 propone HPF di primo ordine indicativi di circa 180 Hz (Full) e 720 Hz (Traditional). Il filtro modulato risonante agisce sul segnale overdriven. La risonanza hardware è regolata tenendo premuto TD e ruotando D, poi riportando D alla posizione iniziale; è salvata allo spegnimento. Filter Mod è attivata dalla pressione prolungata di HG/F e non è salvata sull'hardware. Il trimmer HG è indipendente per L/R.
* **Waterfall:** selettore forme d'onda Sine/Triangle/Random; Random fluido con Depth moderato. Selettore stereo Ø (movimenti opposti), DW (LEFT wet, RIGHT dry), 0° (movimenti concordi). In V, Mix al 100% dà vibrato puro; valori intermedi producono miscele con dry. Il livello di uscita secondario si imposta su hardware tenendo WF e ruotando Mix ed è salvato. EXP WF può assegnarsi a Depth, Speed o Mix. La v2.0 descrive inoltre la disattivazione della manopola assegnata quando il pedale è connesso: conservarla come requisito della specifica v2.0 da verificare sul dispositivo.
* **Delay Llama:** due linee BBD indipendenti fino a 600 ms. Tre pressioni TAP fissano il tempo comune; le suddivisioni per L/R sono 1/8, 1/4 e 1/8 puntato. Con EXP DL disconnesso, ruotare Time sgancia solo quella linea dal tempo TAP. Tenere TAP aumenta temporaneamente il feedback. La v1.2 descrive l'inerzia del tempo, la saturazione morbida e il rumore di clock nel feedback. Il controllo F comune regola la brillantezza delle ripetizioni. Le modalità VIB, PS e RND si assegnano a L, LR o R; Depth a zero spegne la modulazione e in PS/RND funziona come on/off. EXP DL offre Continuous e Pitch Bend temporaneo di circa un semitono, con ritorno al tempo precedente. I trimmer Repeats e Trails sono indipendenti per canale.
* **Trails e Kill Dry:** Trails è attivo di fabbrica; con DL bypassato lascia decadere le ripetizioni già generate, mentre disattivarlo le interrompe. Kill Dry sopprime il segnale diretto dei canali selezionati solo con DL attivo; il bypass lo ripristina. Sull'hardware si usa TAP+DL e il selettore L/LR/R; lo stato Kill Dry non viene conservato allo spegnimento. Il routing `L+R` delle ripetizioni verso LEFT OUT non deve collassare in mono il restante segnale stereo.
* **Tempo reale:** smoothing dei parametri, buffer predisposti in `prepareToPlay()`, assenza di allocazioni e lock nel thread audio, `juce::ScopedNoDenormals`. La v1.2 aggiunge come obiettivi la gestione dei cambi di sample rate, la verifica delle code e del bypass, e la compatibilità fra preset e automazione. Il costo CPU e le soglie di test v2.0 sono obiettivi di validazione, non misure già ottenute.

### 8.2 Differenze APVTS tra v1.2 e v2.0

Gli ID qui sotto sono stringhe di stato e automazione: una rinomina richiede una migrazione esplicita se esistono già progetti, preset o sessioni DAW basati sulla v1.2. La tabella riporta le divergenze; gli ID identici si leggono direttamente nelle rispettive mappe complete.

| Voce | v1.2 | v2.0, riferimento operativo | Decisione / nota |
|---|---|---|---|
| Attenuazione ingresso | `global_level_match` | `global_in_pad` | Rinomina; stessi valori 0/−10/−18 dB. |
| Routing ingresso | `global_input_routing`: MONO/STEREO | `global_in_mode`: Stereo/Mono (L)/Mono (L+R) | La v2.0 aggiunge una modalità DAW di somma L+R; definire esattamente il routing prima di codificarla. |
| Routing delay su LEFT OUT | `global_dl_left_routing` | `dl_left_routing` | Rinomina e spostamento logico nel modulo DL. |
| Trim uscita | `global_out_trim` | `global_out_trim` | Stesso controllo; in v2.0 resta −24…+12 dB. |
| Oversampling TD | Descritto nel testo, non elencato nella mappa | `global_oversampling`: 2x/4x/8x, default 4x | Parametro APVTS aggiunto in v2.0. |
| Connessione EXP WF/DL | Implicita, senza parametri enable | `exp_wf_enable`, `exp_dl_enable`, default Off | Parametri aggiunti per simulare il collegamento. |
| Assegnazione EXP WF | `exp_wf_assign`, default Depth | `exp_wf_assign`, default Speed | Divergenza di default; prevale v2.0 per nuova istanza, da verificare sul dispositivo. |
| Filter Mod TD | `td_fmod_on` | `td_fmod_active` | Rinomina; default Off. |
| Filtro TD | `td_filter_pos` | `td_filter` | La v2.0 precisa Tone con Mod Off e Position con Mod On. |
| Depth/Speed filtro TD | `td_filter_depth`, `td_filter_speed` (Speed 0–100%, default 35%) | `td_fmod_depth`, `td_fmod_speed` (0,1–10 Hz, default 1,5 Hz) | Rinomina; per Speed serve conversione dalla scala normalizzata alla frequenza, con curva definita. |
| Risonanza TD | `td_filter_res`, default 25% | `td_fmod_res`, default 35% | Rinomina e default divergente. |
| Trimmer High Gain | `td_hg_trim_l/r` | `td_trim_hg_l/r` | Rinomina; entrambi −6…+6 dB, default 0. |
| Velocità WF | `wf_speed`: 0–100%, default 35% | `wf_speed`: 0,08–14 Hz, default 0,8 Hz | Conversione di unità/curva richiesta in migrazione. |
| Filtro WF | `wf_filter`: 0–100%, default 65% | `wf_filter`: 1,5–16 kHz, default 10 kHz | Conversione di unità/curva richiesta. |
| Feedback DL L/R | `dl_repeats_l/r`: 0–100% | `dl_repeats_l/r`: 0–115% | v2.0 rende esplicita l'auto-oscillazione oltre 100%; valutare limitazione del loop. |
| Filtro DL | `dl_filter`: 0–100%, default 55% | `dl_filter`: 600–6500 Hz, default 3200 Hz | Conversione di unità/curva richiesta. |
| Hold TAP | `dl_tap_hold` | `dl_tap_hold_fb` | Rinomina. |
| Host Sync | `dl_host_sync` | `dl_sync_host` | Rinomina. |
| Suddivisioni L/R | `dl_subdiv_l/r` | `dl_sub_l/r` | Rinomina; valori e default invariati. |
| Assegnazione modulazione DL | `dl_mod_assign` | `dl_mod_routing` | Rinomina; L/LR/R. |
| Depth modulazione DL | `dl_mod_depth`, default 20% | `dl_mod_depth`, default 0% | Divergenza di default; v2.0 parte con modulazione disattivata. |
| Speed modulazione DL | `dl_mod_speed`, default 35% | `dl_mod_speed`, default 30% | Divergenza di default. |
| Kill Dry | `dl_kill_dry`: Bool Off/On | `dl_kill_dry`: Choice Off/L/LR/R | La v2.0 codifica i canali; la v1.2 descriveva la selezione nel testo, ma non nella tabella. Migrare Bool On solo dopo aver stabilito quale routing rappresentava. |
| Trimmer Repeats L/R | `dl_rep_trim_l/r`: −6…+6 dB, default 0 | `dl_trim_rep_l/r`: 0,8…1,2, default 1 | Cambiano ID e unità/semantica. Non presumere equivalenza numerica. |
| Trimmer Trails L/R | `dl_trails_trim_l/r`: −6…+6 dB, default 0 | `dl_trim_trails_l/r`: 0,5…1,5, default 1 | Cambiano ID e unità/semantica. Non presumere equivalenza numerica. |

### 8.3 Decisioni, conflitti e verifiche aperte

1. **Base editoriale:** la v2.0 governa struttura, mappa APVTS, GUI e roadmap. Le note v1.2 che non la contraddicono sono integrate sopra. L'appendice conserva il testo originale v1.2, incluse tabelle, formule, valori e formulazioni alternative, per una verifica di completezza.
2. **Compatibilità stato:** se esiste un'implementazione o un preset v1.2, creare una tabella di migrazione con versionamento dello stato. Non cambiare gli ID APVTS senza gestire il richiamo di sessioni DAW già salvate. Le differenze di valori, curve e tipi richiedono test su preset reali.
3. **Hardware e DSP:** i nomi JRC4558, MN3207, MN3005/MN3205 e NE570/SA571 e le frequenze/tempi indicativi della v1.2 sono modelli proposti. La scelta finale di coefficienti, rumore, filtri e trimmer va misurata o ascoltata contro l'hardware di riferimento. Le due specifiche non costituiscono da sole una verifica indipendente dell'hardware.
4. **Input Routing:** la terza scelta `Mono (L+R)` della v2.0 va definita e testata rispetto al mono hardware alimentato da LEFT. Mantenere separati comportamento hardware e comodità DAW.
5. **Stati temporanei:** definire esplicitamente la serializzazione di Filter Mod e Kill Dry nel plugin. La v1.2 li descrive come non persistenti sull'hardware, mentre l'automazione e i preset DAW possono richiedere un comportamento diverso.
6. **Range e default divergenti:** prima della codifica finale, approvare con test audio e riferimento hardware i default di EXP WF Assign, Resonance TD, Depth/Speed DL e le conversioni dei controlli percentuali in Hz/kHz o fattori lineari. Qui i valori v2.0 restano operativi; quelli v1.2 non vengono scartati.
7. **Verifica documentale:** il documento unificato registra le affermazioni dei due testi forniti. Le note “da manuale” e “hardware-verified” nei sorgenti non equivalgono, da sole, a una nuova verifica del manuale o dell'unità fisica durante questa unificazione.

## Appendice A. Specifica v1.2 originale conservata integralmente

Il testo seguente è una copia documentale della v1.2. Serve a mantenere anche dettagli, tabelle, diagrammi, formulazioni e valori che differiscono dalla v2.0. Per la progettazione corrente valgono le decisioni della sezione 8 e la specifica v2.0 nelle sezioni 1–7.

# **Documento di Progetto Software & Architettura DSP: JAM Pedals Zenotron VST3/AU Emulation**

**Versione Documento:** 1.2  
**Data:** 11 Dicembre 2026  
**Target:** Plugin Audio VST3 / AU / Standalone (macOS & Windows)  
**Stack Tecnologico Consigliato:** C++20, JUCE Framework (v8+), CMake

## **1\. Panoramica del Progetto e Riferimenti Hardware**

### **1.1 Obiettivo**

Sviluppare un'emulazione digitale (Virtual Analog / Circuit Modeling) del multieffetto analogico true-stereo **JAM Pedals Zenotron**, progettato in collaborazione con Matt Johnson (Jamiroquai) originariamente per tastiere e sintetizzatori e poi esteso a chitarra, basso e insert/mandate da studio. Il plugin deve riprodurre il comportamento sonoro dei tre moduli interni (**Tubedreamer**, **Waterfall**, **Delay Llama**), il flusso del segnale da destra a sinistra sul pannello frontale, le interazioni non lineari, le modellazioni circuitali di riferimento per i blocchi analogici, le funzioni da pannello posteriore e le combinazioni di tasti/footswitch salvate o temporanee, aggiungendo funzionalità moderne da DAW (Preset Manager, MIDI Learn, Host Sync, controllo del livello di oversampling e trim di uscita).

### **1.2 Specifiche Hardware e Modellazione Circuitali di Riferimento**

Il documento distingue chiaramente tra i dati documentati sull'hardware Zenotron e le modellazioni circuitali di riferimento adottate per il motore DSP:

> * **Percorso del segnale:** Completamente analogico e true-stereo, con due motori d'effetto per ciascuno dei tre blocchi in serie: **Tubedreamer → Waterfall → Delay Llama** (fisicamente disposti sul pannello frontale da destra a sinistra: TD a destra, WF al centro, DL a sinistra).  
> * **Alimentazione e specifiche fisiche di riferimento:** Alimentazione 12 V DC center-positive (450 mA), impedenze d'ingresso 1 MΩ (TS sbilanciato high-Z) e 50 kΩ (TRS/XLR bilanciato), impedenza d'uscita 200 Ω, dimensioni massime esclusi i piedini 311 × 173 × 76 mm, peso 1513 g.  
> * **Modellazione BBD in stile MN3207 (Waterfall):** Nel materiale di riferimento non viene dichiarata una sigla chip specifica per lo Zenotron, ma si parla di circuiti analogici BBD per il Waterfall e di due linee analogiche BBD fino a 600 ms per il Delay Llama. Per il Waterfall si adotta come riferimento DSP una modellazione BBD in stile **MN3207** (1024 stadi analogici a catena di condensatori guidati da clock variabile), includendo compander 2:1 / 1:2, filtri anti-aliasing e di ricostruzione, modulazione del clock con interpolazione frazionaria, saturazione morbida e rumore di clock.  
> * **Altri circuiti e componenti nominati nel progetto (modellazione DSP di riferimento):**  
  * **Tubedreamer:** Topologia derivata da Tube Screamer con op-amp in stile **JRC4558**, clipping asimmetrico a diodi al silicio, filtro passa-alto d'ingresso variabile tra *Full* e *Traditional*, controllo *Mix* parallelo, sezione di modulazione del filtro e trimmer interni *HG L* / *HG R*.  
  * **Compander analogico:** Modellazione in stile **NE570 / SA571** (compressione 2:1 in ingresso alla linea BBD ed espansione 1:2 in uscita) per il controllo del rumore e il comportamento dinamico sulle transitorie.  
  * **Delay Llama:** Due linee di ritardo analogiche BBD indipendenti fino a 600 ms ciascuna, modellabili in stile **MN3005 / MN3205** quanto a comportamento analogico delle linee/feedback, con controlli separati L/R di *Time*, *Repeats* e *Level*, filtro comune sulle ripetizioni, modulazioni *VIB*, *PS* e *RND* assegnabili a *L*, *LR* o *R*, *Tap Tempo* comune con suddivisioni indipendenti L/R, *Trails*, *Kill Dry*, espressione *EXP DL* (*Continuous* o *Pitch Bend* di circa 1 semitono) e trimmer interni *Repeats L/R* e *Trails L/R*.

## **2\. Architettura Generale del Sistema**

### **2.1 Diagramma a Blocchi del Flusso Audio (Signal Chain)**

`[IN L/R] --> [Input Pad (0/-10/-18dB)] --> [Input Mode: MONO / STEREO]`  
                                                    `|`  
        `+-------------------------------------------+`  
        `v`  
`+-------------------------------------------------------------------------+`  
`| MODULO 1: TUBEDREAMER (Destra pannello - Oversampling 2x/4x/8x)         |`  
`|  +-> Dry Path (Full-range) ------------------------------------------+  |`  
`|  +-> Wet Path: [Voicing HPF] -> [Asym Clipper + HG] -> [SVF Filter   |  |`  
`|                 Mod (Resonance + Pos + Depth + Speed)]              +-> [Mix & Level]`  
`+-------------------------------------------------------------------------+`  
        `|`  
        `v`  
`+-------------------------------------------------------------------------+`  
`| MODULO 2: WATERFALL (Centro pannello - Stereo BBD Chorus / Vibrato)     |`  
`|  +-> Dry Path ------------------------------------------------------+  |`  
`|  +-> Wet Path: [Compander In] -> [AA Filter] -> [BBD L/R (MN3207-ref  |  |`  
`|                 LFO Sine/Tri/Random + Stereo Mode: O / DW / 0 deg)]   |  |`  
`|                 -> [Post Filter] -> [Compander Out]                 +-> [Mix & WF Out Level]`  
`+-------------------------------------------------------------------------+`  
        `|`  
        `v`  
`+-------------------------------------------------------------------------+`  
`| MODULO 3: DELAY LLAMA (Sinistra pannello - Dual Independent BBD Delay)   |`  
`|  +-> Dry Path (Disattivabile con Kill Dry su L, LR o R) -------------+  |`  
`|  +-> Wet Path L & R (Indipendenti, fino a 600 ms cadauno):              |  |`  
`|       [In] -> (+) -> [Mod BBD Line (<=600ms, Slew + VIB/PS/RND)]       |  |`  
`|               ^  |    -> [Tone Filter] -> [DL Left Routing: L / L+R] -+-> [Level L/R]`  
`|               |  +------ [Repeats + Hold TAP + Soft Sat + Clock Noise]  |`  
`|               +--------- [Trails Decay se bypassato con Trails ON]     |`  
`+-------------------------------------------------------------------------+`  
        `|`  
        `v`  
`[Output Trim + Soft Limiter di Sicurezza] --> [OUT L/R]`

### **2.2 Gestione del Sample Rate e Oversampling**

> * **Sample Rate supportati:** 44.1 kHz, 48 kHz, 88.2 kHz, 96 kHz, 192 kHz.  
> * **Oversampling Modulo 1 (Tubedreamer):** Supporto selezionabile da UI (es. 2x, 4x, 8x; raccomandato almeno 4x a 44.1/48 kHz e 2x/4x a 88.2/96 kHz) tramite juce::dsp::Oversampling per contenere l'aliasing generato dallo stadio di saturazione asimmetrica e dall'eventuale High Gain boost.  
> * **Processing Moduli 2 e 3 (Waterfall & Delay Llama):** Esecuzione al sample rate nativo con interpolazione frazionaria di ordine elevato (Lagrange del 4° ordine o Hermite cubica) per riprodurre la variazione continua del clock analogico BBD senza artefatti a gradino.

## **3\. Specifiche Matematiche e DSP dei Moduli**

### **3.1 Stadio di Ingresso e Pre-Condizionamento**

> * **Level Match / Input Pad:** Attenuazione selezionabile a 0 dB (1.0), \-10 dB (\~0.3162) o \-18 dB (\~0.1259) per adattare segnali di chitarra/basso, tastiere, synth o livelli di linea/interfaccia.  
> * **Input Routing (MONO / STEREO):** In modalità MONO l'ingresso LEFT (MONO) alimenta entrambi i canali interni L/R (in modalita' mono-to-mono o mono-to-stereo a seconda delle uscite attive); in modalità STEREO i canali L e R restano separati.  
> * **Headroom interno e sicurezza:** Modellazione di un margine analogico adeguato ai segnali di tastiera e linea con soft clipping/limiter di sicurezza finale prima dell'uscita.

### **3.2 Modulo 1: Tubedreamer (Stereo Overdrive \+ Filter Modulation)**

Il modulo unisce saturazione asimmetrica in stile JRC4558 \+ diodi al silicio, blend con il segnale dry a banda piena e modulazione di filtro.

> 1. **Voicing Switch (Full / Traditional):**  
   * Full (default di fabbrica): preserva la banda bassa in ingresso all'overdrive, ideale per sintetizzatori, piano elettrico (Rhodes/Wurlitzer) e basso.  
   * Traditional: attenua le frequenze basse che entrano nello stadio di drive (es. filtro passa-alto del 1° ordine intorno a 720 Hz contro \~180 Hz in modalita' *Full*), mantenendo comunque il percorso *Dry* a banda piena.  
> 2. **Gain, High Gain (HG) e Clipping Asimmetrico:**  
   * Controllo G (Gain) per il livello di saturazione e pressione corta sul footswitch HG/F per attivare l'incremento di guadagno **High Gain**.  
   * Modellazione asimmetrica della non-linearita' (es. WDF o funzione asimmetrica differenziabile con pendenze diverse su semionde positive e negative) per generare armoniche pari e dispari e gestire il gain extra del trimmer interno HG L / HG R (livello d'uscita High Gain regolabile separatamente per canale).  
> 3. **Filter Modulation e Risonanza:**  
   * Attivabile tenendo premuto HG/F (stato non salvato allo spegnimento sull'hardware, ma esposto come parametro nel VST; sul pannello l'attivazione e' segnalata dal cambio cromatico del LED).  
   * I controlli F (posizione/frequenza centrale), D (escursione/depth della modulazione) e S (velocita' di modulazione) modulano il filtro sul segnale overdriven lasciando intatto il percorso dry.  
   * **Risonanza del filtro:** Emulazione della regolazione di risonanza intorno alla frequenza di taglio (sull'hardware accessibile tenendo premuto TD e ruotando D, poi riportando D alla posizione originale e salvato allo spegnimento; nel VST esposto anche come parametro diretto e/o tramite la stessa combinazione).  
> 4. **Mix (M) e Level (L):**  
   * M (Mix) miscela il segnale dry non filtrato in frequenza con il segnale saturo/modulato.  
   * L (Level) regola il livello complessivo della miscela dry/wet in uscita dal Tubedreamer verso il Waterfall.

### **3.3 Modulo 2: Waterfall (Stereo BBD Chorus / Vibrato in stile MN3207)**

Il modulo emula un chorus/vibrato analogico stereo basato su doppia linea BBD modellata in riferimento all'**MN3207** (1024 stadi), con compander, filtri dedicati, forme d'onda multiple e modalità stereo avanzate.

> 1. **Catena BBD in stile MN3207 e Compander:**  
   * **Compander (stile NE570 / SA571):** Compressione 2:1 a monte della linea BBD ed espansione 1:2 a valle per ridurre il rumore di fondo e riprodurre la dinamica analogica.  
   * **Filtri anti-aliasing e ricostruzione:** Filtri passa-basso prima e dopo il BBD (intorno a 10-11 kHz) per riprodurre il roll-off naturale delle alte frequenze e prevenire aliasing del clock.  
   * **Linea di ritardo modulata (1024 stadi di riferimento):** Tempo di ritardo nominale nell'ordine di pochi millisecondi (es. \~4-6 ms) modulato dal clock per produrre chorus e vibrato; include saturazione dolce e leggerissimo rumore di clock modulato.  
> 2. **Forme d'Onda LFO (Sine / Triangle / Random):**  
   * Selettore a 3 posizioni: Sine (in alto, escursione morbida), Triangle (al centro, escursione lineare con cambi di direzione netti) e Random (in basso, modulazione irregolare in stile nastro/cassetta usurata, più fluida con D (Depth) moderato).  
   * Controlli D (Depth) e S (Speed).  
> 3. **Modalita' Chorus / Vibrato (C / V), Stereo (Ø / DW / 0°), Filter (F), Mix (M) e Out Level:**  
   * Selettore C / V: C per chorus; V per vibrato (con M a fine corsa orario per vibrato puro, mentre posizioni intermedie miscelano segnale dry generando gradazioni di chorus).  
   * Selettore stereo a 3 posizioni: Ø (in alto: modulazione in direzioni opposte tra L e R), DW (al centro: uscita sinistra wet, uscita destra dry) e 0° (in basso: modulazione concorde/nella stessa direzione).  
   * F (Filter) regola la brillantezza del segnale modulato; M (Mix) regola la miscela dry/wet; inoltre e' modellato il livello d'uscita del Waterfall (sull'hardware regolabile tenendo premuto WF e ruotando M, salvato allo spegnimento).

### **3.4 Modulo 3: Delay Llama (Doppio Delay Analogico Indipendente fino a 600 ms)**

Due linee di ritardo analogiche BBD indipendenti (fino a 600 ms ciascuna, modellabili in riferimento a circuiti BBD come MN3005/MN3205) con tap tempo condiviso e suddivisioni indipendenti per canale.

> 1. **Controlli per Canale (LEFT e RIGHT) e Filtro Comune:**  
   * Controlli indipendenti per ciascun lato: T (Time, fino a 600 ms), R (Repeats / feedback) e L (Level).  
   * Controllo F (Filter) condiviso per regolare la brillantezza delle ripetizioni.  
   * Slew rate / inerzia sul cambio del tempo di ritardo per produrre variazioni d'intonazione analogiche quando si modifica T o si usa l'espressione.  
> 2. **Tap Tempo, Suddivisioni, Hold TAP, Trails e Kill Dry:**  
   * **Tap tempo:** Tre pressioni su TAP impostano il tempo condiviso per entrambe le linee (nel VST affiancabile a Host BPM Sync). Muovendo manualmente una manopola T (senza pedale EXP DL collegato), quella singola linea torna al controllo manuale del tempo mentre l'altra mantiene il tempo impostato.  
   * **Suddivisioni per linea (3 posizioni):** Selettori indipendenti per L e R con tre posizioni: in alto **ottavo (1/8)**, al centro **quarto (1/4)**, in basso **ottavo puntato (1/8.)**. Le suddivisioni si applicano al tempo impostato tramite Tap Tempo.  
   * **Hold TAP:** Tenere premuto TAP aumenta temporaneamente il feedback delle ripetizioni.  
   * **Trails:** Se attivo (default di fabbrica), al bypass del Delay Llama le ripetizioni esistenti sfumano naturalmente; se disattivato, si interrompono immediatamente.  
   * **Kill Dry:** Rimuove il segnale diretto (inclusa l'eventuale elaborazione di Tubedreamer e Waterfall) dal percorso selezionato quando il Delay Llama e' attivo (sull'hardware attivato/disattivato tenendo premuti TAP \+ DL in base alla posizione del selettore L / LR / R; non salvato allo spegnimento; il bypass del DL ripristina il segnale diretto).  
   * **DL Left Routing:** Selettore per inviare all'uscita sinistra solo la linea sinistra (L) oppure entrambe le linee di delay (L+R) mantenendo la separazione del segnale complessivo.  
> 3. **Modulazione del Delay (VIB / PS / RND) e Assegnazione Canali (L / LR / R):**  
   * Selettore modalita' a 3 posizioni: VIB (vibrato, con D per profondita' e S per velocita'), PS (pitch shift con tre pattern ritmici indicati dai tre punti attorno a S; D funge da on/off sopra il minimo) e RND (random, variazione imprevedibile dei tempi di ritardo; D funge da on/off sopra il minimo).  
   * Portando D completamente in senso antiorario la modulazione si disattiva.  
   * Selettore L / LR / R per applicare la modulazione al solo delay sinistro, a entrambi o al solo delay destro (quando il Kill Dry non e' in fase di attivazione/disattivazione).  
> 4. **Espressione Delay (EXP DL) e Trimmer Interni:**  
   * Due modalita' di risposta per il controllo di espressione del delay: Continuous (variazione continua del tempo di ritardo) e Pitch Bend (variazione temporanea dell'intonazione delle ripetizioni di circa un semitono con ritorno al tempo precedente).  
   * Trimmer interni di riferimento per canale: HG L / HG R (livello High Gain), Repeats L / Repeats R (feedback massimo delle ripetizioni) e Trails L / Trails R (durata del decadimento in modalita' Trails).

## **4\. Mappa Completa dei Parametri (APVTS)**

Tutti i parametri devono essere esposti tramite AudioProcessorValueTreeState con smoothing real-time safe.

### **4.1 Parametri Globali e Routing**

| ID Parametro | Nome UI | Tipo | Range / Valori | Default | Note   |
| :---- | :---- | :---- | :---- | :---- | :---- |
| global\_level\_match | Level Match | Choice | 0 dB, \-10 dB, \-18 dB | 0 dB | Attenuazione ingresso |
| global\_input\_routing | Input Routing | Choice | MONO, STEREO | STEREO | MONO alimenta L e R da Left |
| global\_dl\_left\_routing | DL Left Routing | Choice | L, L+R | L | Routing ripetizioni su uscita Left |
| global\_out\_trim | Output Trim | Float | \-24.0 a \+12.0 dB | 0.0 dB | Controllo DAW aggiuntivo |
| exp\_wf\_assign | EXP WF Assign | Choice | Depth, Speed, Mix | Depth | Assegnazione controllo espressione WF |
| exp\_wf\_value | EXP WF | Float | 0.0% a 100.0% | 0.0% | Mappabile via MIDI CC / automazione |
| exp\_dl\_mode | EXP DL Mode | Choice | Continuous, Pitch Bend | Continuous | \~1 semitono in Pitch Bend |
| exp\_dl\_value | EXP DL | Float | 0.0% a 100.0% | 0.0% | Mappabile via MIDI CC / automazione |

### **4.2 Parametri Modulo 1 — Tubedreamer**

| ID Parametro | Nome UI | Tipo | Range / Valori | Default | Note   |
| :---- | :---- | :---- | :---- | :---- | :---- |
| td\_active | TD Active | Bool | Off, On | Off | Footswitch TD |
| td\_high\_gain | TD High Gain | Bool | Off, On | Off | Pressione corta HG/F |
| td\_fmod\_on | TD Filter Mod | Bool | Off, On | Off | Pressione prolungata HG/F |
| td\_voicing | TD Voicing | Choice | Full, Traditional | Full | Combinazione TD \+ HG/F |
| td\_gain | TD Gain (G) | Float | 0.0% a 100.0% | 35.0% | Saturazione overdrive |
| td\_mix | TD Mix (M) | Float | 0.0% a 100.0% | 100.0% | Blend dry / wet |
| td\_level | TD Level (L) | Float | 0.0% a 100.0% | 50.0% | Uscita del modulo TD |
| td\_filter\_pos | TD Filter (F) | Float | 0.0% a 100.0% | 50.0% | Posizione filtro / sweep |
| td\_filter\_depth | TD Depth (D) | Float | 0.0% a 100.0% | 50.0% | Profondita' sweep filtro |
| td\_filter\_speed | TD Speed (S) | Float | 0.0% a 100.0% | 35.0% | Velocita' sweep filtro |
| td\_filter\_res | TD Resonance | Float | 0.0% a 100.0% | 25.0% | Regolazione interna risonanza |
| td\_hg\_trim\_l | TD HG Trim L | Float | \-6.0 a \+6.0 dB | 0.0 dB | Trimmer interno HG L |
| td\_hg\_trim\_r | TD HG Trim R | Float | \-6.0 a \+6.0 dB | 0.0 dB | Trimmer interno HG R |

### **4.3 Parametri Modulo 2 — Waterfall**

| ID Parametro | Nome UI | Tipo | Range / Valori | Default | Note   |
| :---- | :---- | :---- | :---- | :---- | :---- |
| wf\_active | WF Active | Bool | Off, On | Off | Footswitch WF |
| wf\_mode | WF Mode | Choice | C, V | C | Chorus o Vibrato |
| wf\_wave | WF Waveform | Choice | Sine, Triangle, Random | Sine | Alto / Centro / Basso |
| wf\_stereo\_mode | WF Stereo Mode | Choice | Opposite, DW, Same | Opposite | Ø / DW / 0° |
| wf\_depth | WF Depth (D) | Float | 0.0% a 100.0% | 45.0% | Profondita' modulazione |
| wf\_speed | WF Speed (S) | Float | 0.0% a 100.0% | 35.0% | Velocita' modulazione |
| wf\_filter | WF Filter (F) | Float | 0.0% a 100.0% | 65.0% | Brillantezza segnale modulato |
| wf\_mix | WF Mix (M) | Float | 0.0% a 100.0% | 50.0% | In modalita' V, 100% \= vibrato puro |
| wf\_out\_level | WF Output Level | Float | \-6.0 a \+6.0 dB | 0.0 dB | Regolazione livello uscita WF |

### **4.4 Parametri Modulo 3 — Delay Llama**

| ID Parametro | Nome UI | Tipo | Range / Valori | Default | Note   |
| :---- | :---- | :---- | :---- | :---- | :---- |
| dl\_active | DL Active | Bool | Off, On | Off | Footswitch DL |
| dl\_tap\_trigger | DL Tap | Trigger | Momentary | 0 | Footswitch TAP (3 tap \= tempo) |
| dl\_tap\_hold | DL Hold Feedback | Bool | Off, On | Off | Tenendo premuto TAP |
| dl\_host\_sync | DL Host Sync | Bool | Off, On | Off | Sincronizzazione BPM DAW |
| dl\_time\_l | DL Time L (T) | Float | 20 ms a 600 ms | 320 ms | Linea sinistra |
| dl\_time\_r | DL Time R (T) | Float | 20 ms a 600 ms | 480 ms | Linea destra |
| dl\_repeats\_l | DL Repeats L (R) | Float | 0.0% a 100.0% | 35.0% | Feedback linea sinistra |
| dl\_repeats\_r | DL Repeats R (R) | Float | 0.0% a 100.0% | 35.0% | Feedback linea destra |
| dl\_level\_l | DL Level L (L) | Float | 0.0% a 100.0% | 50.0% | Livello linea sinistra |
| dl\_level\_r | DL Level R (L) | Float | 0.0% a 100.0% | 50.0% | Livello linea destra |
| dl\_filter | DL Filter (F) | Float | 0.0% a 100.0% | 55.0% | Brillantezza comune ripetizioni |
| dl\_subdiv\_l | DL Subdiv L | Choice | 1/8, 1/4, 1/8. | 1/4 | Alto / Centro / Basso (su Tap) |
| dl\_subdiv\_r | DL Subdiv R | Choice | 1/8, 1/4, 1/8. | 1/8. | Alto / Centro / Basso (su Tap) |
| dl\_mod\_type | DL Mod Type | Choice | VIB, PS, RND | VIB | Alto / Centro / Basso |
| dl\_mod\_assign | DL Mod Assign | Choice | L, LR, R | LR | Sinistra / Entrambe / Destra |
| dl\_mod\_depth | DL Mod Depth (D) | Float | 0.0% a 100.0% | 20.0% | 0% \= off; in PS/RND sopra il minimo |
| dl\_mod\_speed | DL Mod Speed (S) | Float | 0.0% a 100.0% | 35.0% | Velocita' / pattern PS |
| dl\_trails | DL Trails | Bool | Off, On | On | Code attive dopo bypass |
| dl\_kill\_dry | DL Kill Dry | Bool | Off, On | Off | Rimuove segnale diretto sul percorso |
| dl\_rep\_trim\_l | DL Repeats Trim L | Float | \-6.0 a \+6.0 dB | 0.0 dB | Trimmer interno Repeats L |
| dl\_rep\_trim\_r | DL Repeats Trim R | Float | \-6.0 a \+6.0 dB | 0.0 dB | Trimmer interno Repeats R |
| dl\_trails\_trim\_l | DL Trails Trim L | Float | \-6.0 a \+6.0 dB | 0.0 dB | Trimmer interno Trails L |
| dl\_trails\_trim\_r | DL Trails Trim R | Float | \-6.0 a \+6.0 dB | 0.0 dB | Trimmer interno Trails R |

## **5\. Architettura Software (C++20 / JUCE)**

### **5.1 Struttura delle Directory del Progetto**

`ZenotronVST/`  
`|-- CMakeLists.txt`  
`|-- assets/`  
`|   |-- artwork/                # Grafica stile Zenotron (blu notte, turchese, viola, crema, fianchetti legno)`  
``|   `-- presets/                # Factory presets (.xml / .json)``  
`|-- source/`  
`|   |-- PluginProcessor.h / .cpp`  
`|   |-- PluginEditor.h / .cpp`  
`|   |-- dsp/`  
`|   |   |-- InputStage.h / .cpp`  
`|   |   |-- TubedreamerDSP.h / .cpp`  
`|   |   |-- WaterfallDSP.h / .cpp`  
`|   |   |-- DelayLlamaDSP.h / .cpp`  
``|   |   `-- utils/``  
`|   |       |-- BBDLine.h               # Linea BBD con interpolazione, clock noise e saturazione`  
`|   |       |-- MN3207Model.h           # Modellazione BBD stile MN3207 (1024 stadi di riferimento)`  
`|   |       |-- Compander.h             # Modellazione stile NE570 / SA571 (2:1 / 1:2)`  
`|   |       |-- AsymmetricClipper.h     # Modellazione stile JRC4558 + diodi asimmetrici`  
``|   |       `-- MultiWaveLFO.h          # Sine, Triangle, Random``  
`|   |-- parameters/`  
`|   |   |-- ParameterIDs.h`  
``|   |   `-- ParameterLayout.cpp``  
``|   `-- ui/``  
`|       |-- ZenotronLookAndFeel.h / .cpp`  
``|       `-- components/``  
`|           |-- CustomKnob.h / .cpp`  
`|           |-- ToggleSwitch.h / .cpp`  
`|           |-- FootswitchWithLED.h / .cpp`  
``|           `-- TopBarUtility.h / .cpp``

### **5.2 Requisiti Real-Time Safety (Audio Thread)**

> * **Zero allocazioni dinamiche:** Nessuna allocazione su heap dentro processBlock(); tutti i buffer delle linee di ritardo (incluso il massimo di 600 ms per canale) vengono pre-allocati in prepareToPlay().  
> * **Comunicazione lock-free:** Uso di std::atomic per parametri e indicatori visivi/LED.  
> * **Protezione denormal:** Uso di juce::ScopedNoDenormals all'inizio di processBlock().

## **6\. Design dell'Interfaccia Utente (GUI)**

> * **Orientamento e zone (da destra a sinistra):** Tubedreamer a destra (G, M, L, F, D, S \+ footswitch TD e HG/F), Waterfall al centro (D, S, F, M \+ selettori forma d'onda, C/V e Ø/DW/0° \+ footswitch WF), Delay Llama a sinistra (LEFT e RIGHT con T, R, L per lato, F comune, selettori suddivisioni L/R, VIB/PS/RND, L/LR/R, D, S \+ footswitch DL e TAP).  
> * **Barra superiore di utilita':** Accesso rapido a Level Match, Input Routing, DL Left Routing, Trails, Kill Dry, EXP WF / EXP DL, Host Sync, livello di oversampling e gestione preset.

## **7\. Roadmap di Sviluppo e Testing**

> 1. **Fase 1 — Prototipazione DSP:** Verifica dei modelli circuitali di riferimento (MN3207/BBD, NE570/SA571 compander, JRC4558/clipping asimmetrico, linee BBD 600 ms e modulazioni Delay Llama).  
> 2. **Fase 2 — Core Engine C++ / JUCE:** Implementazione APVTS, routing L/R, Tap Tempo/suddivisioni, kill dry, trails, expression e oversampling.  
> 3. **Fase 3 — Interfaccia Grafica:** Layout fedele all'hardware con controlli accessibili e indicatori di stato.  
> 4. **Fase 4 — Validazione e Preset:** Test multi-sample rate e buffer size, analisi CPU, validazione plugin e creazione factory presets per synth, Rhodes/Wurlitzer, chitarra, basso e insert/mandate da studio.
