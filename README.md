# TURBIN

Fet vågtabells- och fasmodulationssynth som VST3 och AU för macOS, och VST3 för Windows. Phunkshunz AUDIO, serien **MASKINHALLEN**. Syskon till BETONG, FUKT, FRÄS, SMIDET, SMUTS, KOLV, SPÅN och VENTIL.

TURBIN är kraftverket i Maskinhallen: två vågtabellskamrar, ett nav som fasmodulerar, två filter som tål att skrika, sladdar överallt och runt 300 egna ljud att starta från. Allt renderas i dubbel samplingsfrekvens, så höga toner, synk och FM låter rent.

> **Version 2.2 — XY-PLATTAN.** På fliken TURBINEN: dra en punkt och alla 8 makron rör sig på en gång. Höger = mer kaos, upp = ljusare. Mitten = ljudet som det är (dubbelklick tar dig dit). DJUP styr hur långt makrona flyttas, och tärningen ger nya riktningar. Plattan går att automatisera och byts inte när du väljer ljud. Nytt i ackordmaskinen: **RYTM: ARP**, en generativ arpeggiator som spelar ackordets toner en i taget och hittar på slingan själv. XY-plattan styr den: höger = tätare och vildare (med dubbelslag), upp = fler oktaver. **Renare ljud:** FM från navet, VRID och SYNK viker inte längre ner som falska toner i diskanten (upp till 45 dB renare högt upp), och vågtabellerna läses med Hermite-interpolation.

## Ladda ner

https://github.com/phunkshunz/Turbin-VSTi/releases/latest/download/TURBIN-macOS.zip

Ladda inte ner via den gröna knappen **Code**. Den ger bara källkoden, inte pluginet.

## Installera

Dubbelklicka på zip-filen i Hämtade filer. Öppna sedan Terminal och kör:

```
bash ~/Downloads/TURBIN/installera.command
```

**Stäng Bitwig helt och starta igen.** TURBIN ligger bland instrumenten. Kräver macOS 11 eller nyare, Intel eller Apple Silicon.

TURBIN ersätter VALV i det här repot. Gamla VALV ligger kvar i plugin-mappen tills du tar bort den själv.


## Windows

https://github.com/phunkshunz/turbin-vsti/releases/latest/download/TURBIN-Windows.zip

1. Högerklicka på zip-filen och välj **Extrahera alla**.
2. Dubbelklicka på **installera.bat** och svara **Ja** när Windows frågar om administratör.
3. Säger Windows "Windows skyddade datorn": klicka **Mer info** och sedan **Kör ändå**.
4. Starta om din DAW. TURBIN ligger i `C:\Program Files\Common Files\VST3`.

Kräver 64-bitars Windows 10 eller 11.

## Vad finns i maskinen

| Del | Vad den gör |
|---|---|
| **Kammare A och B** | 24 egna vågtabeller med 64 bildrutor var (TURBIN, SÅGBLAD, PULS, SINUSVIK, FORMANT, ORGEL, SKRAMMEL, SYNK, FM, VASS, GLAS, BRUSKAM, TRAPPA, SPEKTRUM, RÖST, STÅL, OKTAV, VÅGVIK, HALVSINUS, KAOS, TRIANGELPULS, SYRA, MOLN). Vridning (BÖJ, SPEGEL, SYNK, KVANT), unison upp till 7 röster med detune och stereo. |
| **NAV** | Sinusmodulator som fasmodulerar A och B, plus B → A. |
| **BRUS** | Brus med färg. |
| **Filter 1 och 2** | LP 12/24, BP, HP, NOTCH, STEGE (fyrpolig, mättad), KAM (stämd) och FORMANT (vokaler). Serie eller parallellt. |
| **DRIV** | RÖR, VIK, KROSS och LIKRIKT per röst. |
| **Envelopes** | AMP, ENV 2 och ENV 3 (som kan loopa). |
| **LFO 1 och 2** | 7 former, fri fart eller i takt, per röst eller följer låten. |
| **STEGVERK** | 16 steg i takt med låten, rita med musen. |
| **Sladdar** | 16 modulationer: 20 källor (envelopes, LFO, stegverk, anslag, tangent, modhjul, tryck, slump och 8 makron) till 27 mål. |
| **Makron** | 8 makron som varje preset kopplar och döper. |
| **Effekter** | CHORUS, DELAY (ping-pong med band), REVERB (åtta linjer), BREDD och master med limiter vid −0,3 dBFS. |
| **Slump** | En tärning på varje kort (kamrarna, navet, brus, driv, filtren, envelopes, LFO, stegverk, sladdar och effekterna), SLUMPA ALLT och ÅNGRA. Slumpen håller sig inom gränser som låter bra, och sladdarnas tärning rör aldrig makrona. |
| **VARVTAL** (nytt i 2.0) | En stor ratt som varvar upp hela synten: position, filter, nav, bredd och driv går upp tillsammans. **TRÖGHET** bestämmer hur lång tid det tar, från direkt till 8 sekunder. Sitter längst till höger bland makrona och på fliken TURBINEN, och finns som källa för sladdarna. |
| **ACKORDMASKIN** (nytt i 2.0) | En tangent blir ett ackord (MOLL 7, MOLL 9, DUB, MOLL 11, SUS 2, SUS 4, KVINT, DUR 7). **RYTM**: HÅLL, eller STAB, DUB, PULS, EUKLID och TAKT i takt med låten. **VANDRA** flyttar ackordet genom en mörk ackordföljd var 1–8 takt. **SPRIDNING**, **LIV** och **SJÄLV** (spelar själv när låten går). Byts inte när du väljer ljud. |
| **Presets** | Runt 320 i 14 kategorier: BAS, SUB, SYRA, LEAD, STAB, PAD, PLOCK, KLANG, ATMO, SEKVENS, PERK, FX, RÖST och DUB (nya ackordljud). **SNURRA** slumpar fram nya ljud, **SPARA** lägger dina egna i Musik/Phunkshunz/TURBIN Presets. |

## Bygga själv

```
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="x86_64;arm64"
cmake --build build --config Release
```
