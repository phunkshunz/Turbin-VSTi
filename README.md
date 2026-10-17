# VALV

Synth med stort ljudbibliotek, som VST3 och AU för macOS. Phunkshunz AUDIO, serien **MASKINHALLEN**. Syskon till BETONG, ARMERING, FUKT, KOLV och SMUTS.

Valvet är där ljuden förvaras: tunga basar, 303-syra, dub-stabs, leads, mattor och udda, djupa ljud. Allt ska gå att lyssna på: ekot kan aldrig skena och filtret skriker aldrig.

Klicka på loggan uppe till vänster för att läsa om båtvarvet Docklands.

## Ladda ner

https://github.com/phunkshunz/Valv-VSTi/releases/latest/download/VALV-macOS.zip

Ladda inte ner via den gröna knappen **Code**. Den ger bara källkoden, inte pluginet.

## Installera på Mac

Dubbelklicka på zip-filen i Hämtade filer. Öppna sedan Terminal och kör:

```
bash ~/Downloads/VALV/installera.command
```

Starta om Bitwig, eller tryck **Rescan** under Settings › Locations › Plug-ins. Sök på VALV.

## Så funkar den

**Spela:** med MIDI från Bitwig eller ett keyboard, eller klicka på tangenterna längst ned. C3 = mitten-C, som i Bitwig.

**VALVET** (till vänster): 76 ljud i sex grupper. Klicka på en grupp, klicka på ett ljud. Du kan också bläddra med ◀ ▶ uppe i mitten. Ljuden syns också i Bitwigs preset-lista. Alla är volymjusterade så att de låter ungefär lika starkt.

| Grupp | Stil |
|---|---|
| BAS | tunga, rullande basar |
| ACID | 303-syra med glid och accent |
| STAB | korta ackord, dub och Detroit |
| SYNTH | leads, hoovers och signaler |
| YTA | mattor och långa ytor |
| DJUP | udda, feta och djupa ljud |

### TÄRNINGAR
- **Stora tärningen** uppe i mitten: blandar två ljud ur samma grupp till ett nytt.
- **Vid varje panelrubrik** (OSC, FILTER, KUVERT, LFO och EFFEKT): slumpar bara den panelen.
- Tärningarna har gränser: resonans, eko och rum kan aldrig gå så långt att det skriker eller skenar.
- **ÅNGRA:** backar senaste slaget eller ljudbytet, upp till 30 steg.

### OSC
- **VÅG A / VÅG B:** glider från såg till fyrkant.
- **SKEV:** trycker ihop vågen så att den blir sned och nasal.
- **OKTAV:** -2 till +1.
- **OSC B, B TON och B FIN:** den andra oscillatorn. TON +7 ger en kvint. Lite FIN ger fetare, svävande ljud.
- **SUB:** fyrkant en oktav under. **BRUS:** vitt brus.
- **FM:** OSC B vrider tonhöjden på OSC A. Metalliskt och klockigt.
- **VECK:** vågen viks när den slår i taket.
- **BREDD:** sprider ackord i stereo.

### FILTER
- **Ladder 24:** fet och rund. **Acid 18:** 303-likt. **Mjuk 12:** öppnare.
- **CUTOFF, RESONANS** och **ENV-MOD** (hur mycket filtret öppnas vid varje ton).
- **TANGENT:** filtret följer tonhöjden. **DRIV IN:** mättnad in i filtret.
- **ACCENT:** hur mycket hårda anslag (velocity 100 eller mer) sticker ut.

### SPEL
- **Poly:** ackord, åtta röster. **Mono:** en ton i taget. **Bunden:** överlappande toner glider utan ny attack, som på en 303.
- **GLID:** hur lång tid tonen glider. **VOLYM:** ljudets volym.
- **NIVÅ** och **SÄKERHETSVENTIL:** visar hur starkt det låter och när ventilen tar i. Ventilen gör att VALV aldrig kan skära sönder öronen.

### KUVERT
Övre raden (cyan) styr filtret, nedre raden (orange) styr volymen: ATTACK, DECAY, SUSTAIN och RELEASE.

### LFO
- **Form:** sinus, triangel, fyrkant eller slump.
- **TAKT** på: följer Bitwigs tempo (välj 1/4, 1/8 och så vidare). Av: egen HASTIGHET.
- **TILL FILTER, TILL TON** och **TILL VOLYM:** vart LFO:n går.
- Modhjulet på keyboardet lägger till mer LFO på filtret.

### EFFEKT
- **DRIV:** mättnad på hela ljudet.
- **EKO:** dub-eko i takt. EKO-ÅTER har tak, så det aldrig skenar. EKO-TON gör ekot mörkare eller ljusare.
- **RUM** och **RUM-STORLEK:** rumsklang.

## För utvecklare

`tools/ValvTest.cpp` spelar alla ljud genom motorn, letar efter fel och mäter volymen. Volymerna i `src/Presets.h` kommer därifrån.
