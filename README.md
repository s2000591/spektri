# Spektri

Additiivinen syntikka (VST3 + Standalone, Windows). Jokainen ääni koostuu enintään 64 siniosasävelestä, joita muotoillaan suoraan spektrin tasolla. Ääneen saa vokaalit, phaserin tapaan liikkuvan kamman, osasävelten yli kulkevan seulan, välkehtivän kimalluksen, hitaasti avautuvan spektrisen suotimen, pomppivan pallon tapaan kiihtyvän liikkeen (bouncer) ja epäharmoniset venytykset ja siirrot. Kaikki muotoilu kohdistuu suoraan osasäveliin.

Ulkoasu on 90-luvun lopun additiivisten syntikoiden (Kawai K5000 -henkinen) hengessä: grafiittipaneeli, valkoiset painatukset ja sininen taustavalaistu LCD, jossa osasävelet 1–64 näkyvät pylväinä reaaliajassa.

![Käyttöliittymä](samples/kayttoliittyma.png)

Ääniketju (8-äänisesti polyfonisesti):

osasävelet (taajuus = perus × k^venytys + siirto) → voimakkuudet (kirkkaus, parilliset, vokaali, kampa, seula, kimallus, häivytys, spektriverho, pomppu) → normitus → spektrinen suodin → ADSR → jälkisuodin → jousikaiku → turvaketju

Taso normitetaan osasävelten energiasta, joten spektrin muokkaus ei hypäytä voimakkuutta. Suodin tulee normituksen jälkeen, joten se vaimentaa kuten oikea alipäästö.

## Uutta 0.5.0

Jälkisuotimet tulevat uudemmasta kirjastosta. VCS3 keveni noin 18 → 8 % ja Steiner-Parker 9 → 6 % yhdestä ytimestä (pilvikone), muut vähemmän.

- **19 uutta Z-plane-suodinta** Jälkisuodin-listan lopussa, esimerkiksi Kissan suu, Ontto puu ja Haamukuoro. Vanhat projektit toimivat. Jos olet piirtänyt DAWiin automaatiota suotimen **valinnalle**, tarkista se, koska lista piteni.
- **MS-20 kuulostaa erilaiselta:** uusi malli on mitattu oikeasta laitteesta ja on kirkkaampi (1–4 kHz noin +3 dB). **VCS3:n** ylin diskantti on hieman pehmeämpi (4–16 kHz noin −2,6 dB).
- Tehdaspreseteissä taajuuskaistat pysyivät 0,1 dB:n sisällä. Suotimen läpi kulkeva ääni tulee 16–31 näytettä (enintään 0,65 ms) myöhemmin.
- Ei kokeiltu DAWissa eikä kuunneltu.

## Säätimet

| Osio | Säätimet | Selitys |
|---|---|---|
| Osasävelet | Osasäveliä, Venytys, Siirto, Kirkkaus, Parilliset, Hajonta | **Venytys** venyttää tai puristaa osasävelten välejä, jolloin ääni muuttuu kellomaiseksi tai metalliseksi. **Siirto** siirtää kaikkia osasäveliä yhtä monta hertsiä, kuten taajuussiirrin: harmoninen ääni muuttuu epäharmoniseksi. **Kirkkaus**: − = sini, 0 = saha, + = kirkas. **Parilliset**: − = vain parittomat (kantti, urut), + = vain parilliset (ontto ääni). **Hajonta** = osasävelten pieni keskinäinen epävire, joka kuulostaa kuorolta |
| Sävy, Kampa, Kimallus | Kirkkaus, Parilliset, Vokaali, Formantti, Kampa, Tiheys, Liike, Kimallus | **Vokaali** liukuu A → E → I → O → U, ja **Formantti** säätää, kuinka paljon se muotoilee ääntä. **Kampa** kuoppaa spektriä logaritmisella taajuusakselilla. **Liike** liikuttaa kampaa ylös tai alas, jolloin syntyy phaser-mainen pyyhkäisy osasävel kerrallaan. **Kimallus** = jokainen osasävel välkehtii omaan tahtiinsa |
| Seula | Seula, Askel, Liike | Kamman sukulainen, mutta ikkuna kulkee **osasävelnumeroiden** yli: osasävelet soivat vuorotellen kuin harmoninen arpeggio. **Askel** = kuinka monen osasävelen välein seula toistuu, **Liike** = suunta ja nopeus. Perusosasävel säilyy aina |
| Suodin | Cutoff, Reso, Verho, Avautuminen | Spektrinen alipäästö (24 dB/okt) ja resonanssipiikki. **Verho +** = suodin alkaa kiinni ja avautuu **Avautuminen**-ajassa cutoffiin asti (hitaasti aukeava formanttipadi), **Verho −** = sulkeutuu cutoffista alas |
| Pomppu | Pomppu, Väli, Kimmoisuus, Kaiut, Kiihdytys, Ping, Muoto, Hajonta | Mehr Music Machines Oneshot -henkinen modulaatiotapahtuma (kirjaston `kfx::Kaikuverho`): jokainen nuotti laukaisee pingin ja sen kaiut, jotka nykäisevät suodinta, kampaa, seulaa ja kirkkautta. Oletuksilla kiihtyvä ja hiipuva pomppusarja kuin pomppiva pallo. **Väli** = ensimmäinen kaikuväli, **Kimmoisuus** = kaiun korkeus edelliseen nähden ja (Kiihdytys 0:lla) kuinka paljon väli lyhenee, **Kaiut** = enimmäismäärä 1–36, **Kiihdytys** lisää tai vähentää välien muutosta (negatiivinen = tasaiset tai hidastuvat kaiut), **Ping** = pingin pituus väleinä, **Muoto** = Sini, Kolmio, Isku, Nousu, Kantti, Laskeva, Aalto (kaksinapainen) tai Porras (satunnaiset askeleet), **Hajonta** = ajoituksen satunnaisuus |
| Jälkisuodin | Tyyppi, Cutoff, Reso, Drive, Morph, LFO, LFO-määrä, Verho, Verhoaika, Seuranta | Stereosuodin kaikkien äänten summalle (vasen ja oikea ovat eri yksilöitä, joten analoginen hajonta levittää). Tyypit kirjastosta: **Moog, SEM, MS-20, IR3109, Polivoks, Wasp, Steiner-Parker, VCS3, Serge** sekä **Z-plane-kuutiot** (Vokaali A-U, Faasari, Kampa-kello, Puhelin-ilma, Lihava basso, Vesipisara, Metallikello, Dissonanssi, Harmoninen kampa, Partaterä, Radiokaaos). LFO ja jokaisesta nuotista laukeava verho liikuttavat Z-planen ja SEM:n morphia, muilla cutoffia. **Seuranta**: cutoff seuraa viimeksi soitettua nuottia. Esim. Z: Harmoninen kampa + Seuranta 100 % + cutoff 262 Hz → kampa osuu soitetun nuotin yläsäveliin |
| Aika | Attack, Decay, Sustain, Release, Häivytys, Spektriverho | **Häivytys** sammuttaa ylemmät osasävelet nopeammin, kuten kielessä tai kellossa. **Spektriverho** tummentaa ääntä verhon laskiessa: kirkas isku ja pehmeä häntä |
| Ulos | Viritys, Leveys, Jousi, Mono, Liuku, Voimakkuus | Leveys levittää parittomat ja parilliset osasävelet stereokuvan eri puolille. Jousikaiku tulee kirjastosta (`kfx::Spring`) |

LCD näyttää osasävelet 1–64 C3-nuotilla, ja kampa, seula ja suodin näkyvät siinä reaaliajassa.

## Tehdaspresetit

| # | Preset | Näyte |
|---|---|---|
| 0 | Init | `samples/00_init.mp3` |
| 1 | Matto | `samples/01_matto.mp3` |
| 2 | Vokaali | `samples/02_vokaali.mp3` |
| 3 | Kampa | `samples/03_kampa.mp3` |
| 4 | Venytetty kello | `samples/04_venytetty_kello.mp3` |
| 5 | Urut | `samples/05_urut.mp3` |
| 6 | Kimallus | `samples/06_kimallus.mp3` |
| 7 | Siirtobasso | `samples/07_siirtobasso.mp3` |
| 8 | Goa-kampa | `samples/08_goa_kampa.mp3` |
| 9 | Lasiharmoni | `samples/09_lasiharmoni.mp3` |
| 10 | Kuorodrooni | `samples/10_kuorodrooni.mp3` |
| 11 | Formanttipadi | `samples/11_formanttipadi.mp3` (suodin avautuu 6 sekunnissa) |
| 12 | Seula-arpeggio | `samples/12_seula_arpeggio.mp3` |
| 13 | Pomppiva pallo | `samples/13_pomppiva_pallo.mp3` |
| 14 | Avautuva kampa | `samples/14_avautuva_kampa.mp3` |
| 15 | Goa-seula | `samples/15_goa_seula.mp3` |
| 16 | Metallikellomatto | `samples/16_metallikellomatto.mp3` (Z: Metallikello, LFO liikuttaa) |
| 17 | Harmoninen kampa | `samples/17_harmoninen_kampa.mp3` (Z: kampa seuraa nuottia) |
| 18 | Moog-padi | `samples/18_moog_padi.mp3` |
| 19 | Vesipisarat | `samples/19_vesipisarat.mp3` (Z: Vesipisara, verho) |
| 20 | Radiokuoro | `samples/20_radiokuoro.mp3` (Z: Radiokaaos) |
| 21 | Polivoks-drooni | `samples/21_polivoks_drooni.mp3` |
| 22 | Kaikuvat iskut | `samples/22_kaikuvat_iskut.mp3` (tasaiset kaiut kahdeksasosin, 138 BPM) |
| 23 | Porraskello | `samples/23_porraskello.mp3` (Muoto: Porras, hajonta) |

## Rakentaminen

```sh
git clone --recursive https://github.com/s2000591/spektri
cmake -B build && cmake --build build --config Release
```

GitHub Actions kääntää Windows-version jokaisesta pushista (Artifacts: `Spektri-Windows`). Kun versio nostetaan `CMakeLists.txt`:ssä, mainin build tekee julkaisun.

```sh
cmake -B build -DSP_BUILD_TESTS=ON && cmake --build build --target RenderTest && ./build/RenderTest_artefacts/Release/RenderTest out
g++ -O2 -std=c++17 -Ilib/kirjasto/include tools/render.cpp -o render && ./render out   # moottori ilman JUCEa
```

## Ideoita myöhemmäksi

- Jäädytys ja spektrin "maalaus": tallenna hetken spektri ja liu'uta kahden välillä
- Resynteesi: osasävelten voimakkuudet äänitiedostosta
- Morph kahden spektrin välillä, kuten Miaussa
