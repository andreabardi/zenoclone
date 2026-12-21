---
name: Zenoclone di Andrea Bardi
description: Sistema visivo estratto dall'editor Windows VST3 JUCE esistente.
colors:
  ink: "#121a2c"
  cream: "#f3eed5"
  purple: "#9a3d8a"
  turquoise: "#45b8c8"
  wood-dark: "#b88a55"
  wood-light: "#ebc68c"
  wood-grain: "#7d542d"
  metal-dark: "#777d86"
  metal-face: "#c7c9c7"
  screw: "#7c8289"
  peak-warning: "#ffad6e"
  white: "#ffffff"
  black: "#000000"
typography:
  display:
    fontSize: "25px"
    fontWeight: 700
  headline:
    fontSize: "23px"
    fontWeight: 700
  title:
    fontSize: "22px"
    fontWeight: 700
  body:
    fontSize: "12px"
  label:
    fontSize: "11.5px"
    fontWeight: 700
  rear-label:
    fontSize: "12px"
    fontWeight: 700
  footswitch-label:
    fontSize: "13px"
    fontWeight: 700
rounded:
  wood: "5px"
  inset: "10px"
  panel: "12px"
  footswitch-strip: "14px"
components:
  panel-waterfall:
    backgroundColor: "{colors.purple}"
    textColor: "{colors.cream}"
    rounded: "{rounded.panel}"
  panel-tubedreamer:
    backgroundColor: "{colors.turquoise}"
    textColor: "{colors.ink}"
    rounded: "{rounded.panel}"
  combo:
    backgroundColor: "{colors.ink}"
    textColor: "{colors.cream}"
  button:
    backgroundColor: "{colors.ink}"
    textColor: "{colors.cream}"
  button-on:
    backgroundColor: "{colors.purple}"
    textColor: "{colors.cream}"
  rotary:
    textColor: "{colors.ink}"
  footswitch-strip:
    backgroundColor: "{colors.ink}"
    rounded: "{rounded.footswitch-strip}"
---

# Design System: Zenoclone di Andrea Bardi

## Overview

L'autorità visiva confermata è la foto dell'outboard indicata dall'utente
(file non redistribuito nel repository).
Questo documento registra l'implementazione, non propone un redesign né una
metafora aggiuntiva: campi viola e turchesi su base blu notte, manopole crema
smerlate, footswitch metallici e fianchetti in legno.

Il nome è Zenoclone, il produttore Andrea Bardi. Robot e pianeta sono disegni
vettoriali originali: il plugin non incorpora la fotografia né il marchio JAM.
La piattaforma è Windows VST3 con componenti JUCE nativi, non una pagina web.

**Key Characteristics:**
- Pannelli colorati e controlli fisicamente riconoscibili.
- Gerarchia compatta con etichette, valori numerici e LED.
- Un'unica tela scalata uniformemente; vista frontale e vista Rear & Trimmers.

Fonti: `source/ui/ZenLookAndFeel.h`, `source/PluginEditor.cpp`,
`source/PluginEditor.h`, `PRODUCT.md`, `.impeccable/surfaces/plugin-editor.md`,
`.impeccable/review/front-1200.png` e `.impeccable/review/rear-1200.png`.
Le immagini documentano l'aspetto a 100%; per gli stati aggiornati prevale il
codice, inclusa la correzione della trasparenza delle manopole disabilitate.

## Colors

I token nel frontmatter riportano i valori RGB effettivi del codice JUCE,
senza il prefisso alpha opaco `ff` dei letterali ARGB.

### Primary
- **Turquoise:** pannelli TubeDreamer e delay stereo, indicatori, LED e bordi.
- **Purple:** Waterfall, zona superiore delay, pulsanti selezionati e highlight
  dei menu. Il LED Filter Mod usa una variante schiarita calcolata in JUCE.

### Neutral
- **Ink:** chassis, campi di selezione e testo sulle superfici chiare.
- **Cream:** manopole e testo su base scura o viola; inserto MOD/TO.
- **Wood dark / light / grain:** gradiente e venature dei fianchetti.
- **Metal dark / face, white, screw:** footswitch e viti.
- **Black:** ombre delle manopole.

Il colore **peak-warning** sostituisce il turchese nei meter quando il picco
è almeno 1. Le varianti `brighter`, `darker`, `withAlpha` e
`interpolatedWith` restano derivate JUCE: non sono ulteriori tinte arbitrarie.
Il pannello rear usa `ink.brighter(0.12f)` con bordo turchese.

## Typography

Il codice usa `juce::FontOptions` senza fissare una famiglia: è il font
predefinito JUCE risolto sulla piattaforma. Non è confermato alcun font
proprietario o incorporato. I valori `px` del frontmatter esprimono unità
logiche della tela a 100%, non CSS o pixel fisici garantiti.

- **Display:** nome Zenoclone.
- **Headline:** nomi delle tre sezioni frontali.
- **Title:** titolo Rear & Trimmers.
- **Body:** messaggio di stato, stile regolare.
- **Label / rear-label:** nomi dei parametri, stile Bold.
- **Footswitch-label:** didascalie e stato ON/OFF, stile Bold.

Andrea Bardi è a 14 unità Bold; il sottotitolo rear è a 13 Bold.
Annotazioni e nomi dei canali sono a 10–11 Bold. ComboBox, campi e pulsanti
non ridisegnati mantengono la tipografia del LookAndFeel JUCE.
Non esiste una scala tipografica proporzionale dichiarata né un tracking fissato.

## Layout

La tela logica è 1200×720, rapporto 5:3. Il resize libero è disattivato.
Il selettore offre 75%, 100%, 125%, 150%: rispettivamente 900×540,
1200×720, 1500×900 e 1800×1080. `resized()` applica alla tela una
trasformazione uniforme basata sulla larghezza; non esistono breakpoint o reflow.

Barra superiore: identità a sinistra, preset e Load/Save, meter IN/OUT,
MIDI LEARN, scala e pulsante rear. Tutti i widget sono allineati a y=18,
altezza 28: preset x=232/w=224, Load x=464/w=52, Save x=524/w=52,
LEARN x=778/w=152, scala x=942/w=68, rear x=1022/w=140.
La zona x=592–762 è riservata ai meter; gli intervalli fra controlli
sono di 8–16 unità. LEARN mantiene spazio per il testo di attesa CC e
resta nascosto nella vista rear, senza spostare gli altri controlli.
I test verificano contenimento, assenza di intersezioni e hit-test
alle quattro scale, in entrambe le viste. Gli screenshot generati dai test
comprendono anche gli stati LEARN di selezione e attesa CC.
Il fronte dispone Delay Llama a sinistra
(x=38, larghezza 440), Waterfall al centro (x=484, larghezza 337),
TubeDreamer a destra (x=827, larghezza 335), con inizio a y=74.
Gli intervalli orizzontali fra queste sezioni sono di 6 unità.
Delay comprende inserto MOD/TO e due righe LEFT/RIGHT.

Rear & Trimmers sostituisce i controlli frontali con un pannello
(38, 74, 1124, 507): 26 parametri su quattro colonne, passo orizzontale
278 e verticale 52, fino a sette righe per colonna. Learn WF/DL sono in alto.
La fascia dei cinque footswitch resta visibile in entrambe le viste
(38, 587, 1124, 111), con stato testuale sotto, a y=698.
Queste sono coordinate della superficie esistente, non una griglia universale.

## Elevation & Depth

La profondità è disegnata in JUCE: ombra nera al 35% sotto ogni manopola,
raggio 5 e offset (2, 3), gradiente crema schiarito/scurito e contorno ink
al 50%. Footswitch con gradiente bianco/metallo, cerchi concentrici e
abbassamento di 3 unità durante la pressione. I fianchetti hanno gradiente
orizzontale e venature al 18%. I pannelli colorati non hanno ombre portate.
Non sono presenti token CSS `box-shadow` o un sistema di elevazione web.

## Shapes

Pannelli principali e rear con angoli morbidi; inserti delay leggermente
più stretti; fascia footswitch più arrotondata, secondo i token frontmatter.
Fianchetti e parti del robot usano raggio 5.
Le manopole hanno dieci smerlature, undici punti di scala e indice scuro.
Il raggio deriva dal 36% del lato minore dell'area di disegno.
Il footswitch esterno è un cerchio di diametro 48 unità; LED e viti sono
circolari. Queste forme restano distinte dai controlli standard JUCE.

## Components

- **Manopole:** `RotaryHorizontalVerticalDrag`, valore editabile sotto
  (90×20), doppio clic per il default. Anello crema di spessore 2 quando
  hanno focus tastiera. Il disegno completo della manopola disabilitata è
  composto in un layer al 40% di opacità, non soltanto il suo indice.
  L'assegnazione expression disabilita il corrispondente controllo Waterfall
  o i due TIME delay; SPEED modulazione dipende dal tipo selezionato.
- **Rear:** slider orizzontali con valore editabile a destra (65×20),
  ComboBox e ToggleButton collegati ai parametri APVTS. Il pannello
  espone routing, expression e calibrazioni; non è una finestra separata.
- **ComboBox e menu:** fondo ink, testo crema, bordo crema al 35%;
  highlight dei popup viola. I menu mantengono il comportamento JUCE.
- **Pulsanti:** fondo ink, stato selezionato viola, testo crema.
  Rear & Trimmers commuta la vista; Learn WF/DL mostrano attesa CC o
  assegnazione corrente. Load/Save aprono il selettore file asincrono JUCE.
- **Footswitch:** TAP, DL, WF, HG/F, TD; il focus è un bordo turchese
  arrotondato di spessore 2. Hover schiarisce la faccia metallica.
  DL/WF/TD mostrano anche ON/OFF. Tre tap impostano il tempo;
  tenere TAP per 500 ms attiva hold feedback, rilasciarlo lo disattiva.
  HG/F breve cambia High Gain; hold di 500 ms commuta Filter Mod.
  Il LED HG/F diventa viola schiarito quando Filter Mod è attivo e
  la didascalia distingue HG ON, F ON e HG + F.
- **Feedback:** timer editor a 30 Hz per meter, LED, messaggi, MIDI Learn,
  expression e stato dei controlli. TAP lampeggia sulla fase del processor,
  WF varia luminosità sulla sua fase. Tooltip dopo 700 ms.
  La riga di stato mostra istruzioni o errori di caricamento/salvataggio.
- **Illustrazioni:** robot nel Waterfall e pianeta nella fascia inferiore;
  disegnati a vettori, separati dalle superfici interattive.

L'ordine visivo è DL/WF/TD, mentre la catena audio indicata è TD→WF→DL.
Nomi accessibili, tooltip e focus sono presenti nel codice, ma non equivalgono
a una certificazione: qui non sono verificati integralmente mouse, tastiera,
screen reader, contrasto o comportamento in tutte le DAW e scale.
I due screenshot non dimostrano hover, hold, focus o navigazione tastiera.

## Do's and Don'ts

### Do:
- **Do** preservare la fotografia fissata come riferimento e l'identità di Zenoclone di Andrea Bardi.
- **Do** mantenere scala uniforme e rapporto 5:3 nelle quattro dimensioni disponibili.
- **Do** distinguere stato acceso/spento anche con testo e conservare i segnali di focus.
- **Do** verificare interazioni e leggibilità nella DAW Windows oltre agli screenshot.

### Don't:
- **Don't** sostituire la direzione esistente con un tema web o una nuova metafora.
- **Don't** incorporare la fotografia o riutilizzare il marchio JAM nel plugin.
- **Don't** dichiarare una famiglia tipografica non fissata dal codice.
- **Don't** confondere l'ordine visivo con la catena audio o dichiarare accessibilità certificata.
