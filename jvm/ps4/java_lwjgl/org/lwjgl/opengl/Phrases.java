package org.lwjgl.opengl;

/** Annonces de l'écran partagé dans la langue du launcher (-Dps4.langue=fr_fr) ; l'anglais à défaut. */
final class Phrases {
    static final int MANETTE = 1, BIENTOT = 2, ECHEC = 3;
    private static final String[] T = {
        "fr|Joueur 2 : allume ta manette et appuie sur OPTIONS|Joueur 2 : bientôt prêt...|Joueur 2 : le monde n'a pas pu s'ouvrir",
        "en|Player 2: turn on your controller and press OPTIONS|Player 2: almost ready...|Player 2: the world could not be opened",
        "es|Jugador 2: enciende tu mando y pulsa OPTIONS|Jugador 2: casi listo...|Jugador 2: no se pudo abrir el mundo",
        "pt_br|Jogador 2: ligue o controle e aperte OPTIONS|Jogador 2: quase pronto...|Jogador 2: não foi possível abrir o mundo",
        "pt|Jogador 2: ligue o comando e prima OPTIONS|Jogador 2: quase pronto...|Jogador 2: não foi possível abrir o mundo",
        "de|Spieler 2: Schalte deinen Controller ein und drücke OPTIONS|Spieler 2: gleich bereit...|Spieler 2: Die Welt konnte nicht geöffnet werden",
        "it|Giocatore 2: accendi il controller e premi OPTIONS|Giocatore 2: quasi pronto...|Giocatore 2: impossibile aprire il mondo",
        "nl|Speler 2: zet je controller aan en druk op OPTIONS|Speler 2: bijna klaar...|Speler 2: de wereld kon niet worden geopend",
        "pl|Gracz 2: włącz kontroler i naciśnij OPTIONS|Gracz 2: już prawie...|Gracz 2: nie udało się otworzyć świata",
        "ru|Игрок 2: включи геймпад и нажми OPTIONS|Игрок 2: почти готово...|Игрок 2: не удалось открыть мир",
        "uk|Гравець 2: увімкни контролер і натисни OPTIONS|Гравець 2: майже готово...|Гравець 2: не вдалося відкрити світ",
        "tr|2. oyuncu: kolunu aç ve OPTIONS tuşuna bas|2. oyuncu: neredeyse hazır...|2. oyuncu: dünya açılamadı",
        "el|Παίκτης 2: άνοιξε το χειριστήριο και πάτα OPTIONS|Παίκτης 2: σχεδόν έτοιμο...|Παίκτης 2: ο κόσμος δεν άνοιξε",
        "cs|Hráč 2: zapni ovladač a stiskni OPTIONS|Hráč 2: už to bude...|Hráč 2: svět se nepodařilo otevřít",
        "hu|2. játékos: kapcsold be a kontrollered és nyomd meg az OPTIONS gombot|2. játékos: mindjárt kész...|2. játékos: a világot nem sikerült megnyitni",
        "ro|Jucătorul 2: pornește controlerul și apasă OPTIONS|Jucătorul 2: aproape gata...|Jucătorul 2: lumea nu a putut fi deschisă",
        "sv|Spelare 2: slå på handkontrollen och tryck på OPTIONS|Spelare 2: snart klar...|Spelare 2: världen kunde inte öppnas",
        "da|Spiller 2: tænd din controller og tryk på OPTIONS|Spiller 2: næsten klar...|Spiller 2: verdenen kunne ikke åbnes",
        "fi|Pelaaja 2: kytke ohjain ja paina OPTIONS|Pelaaja 2: melkein valmista...|Pelaaja 2: maailmaa ei voitu avata",
        "n|Spiller 2: slå på kontrolleren og trykk OPTIONS|Spiller 2: snart klar...|Spiller 2: verdenen kunne ikke åpnes",
        "ja|プレイヤー2：コントローラーをオンにしてOPTIONSボタンを押してください|プレイヤー2：まもなく準備完了...|プレイヤー2：ワールドを開けませんでした",
        "ko|플레이어 2: 컨트롤러를 켜고 OPTIONS 버튼을 누르세요|플레이어 2: 곧 준비됩니다...|플레이어 2: 월드를 열 수 없었습니다",
        "zh_tw|玩家 2：開啟控制器並按 OPTIONS 按鈕|玩家 2：快好了...|玩家 2：無法開啟世界",
        "zh|玩家 2：打开手柄并按 OPTIONS 键|玩家 2：马上就好...|玩家 2：无法打开世界",
        "ar|اللاعب 2: شغل وحدة التحكم واضغط زر OPTIONS|اللاعب 2: سيجهز قريبا...|اللاعب 2: تعذر فتح العالم",
    };
    private static String[] choix;
    static String de(int n) {
        if (choix == null) {
            String l = System.getProperty("ps4.langue", "fr_fr").toLowerCase(java.util.Locale.ROOT);
            choix = T[1].split("\\|");
            for (String t : T) { String[] p = t.split("\\|"); if (l.startsWith(p[0])) { choix = p; break; } }      // « nl » passe avant « n » (norvégien), pt_br avant pt
        }
        return choix[n];
    }
    private Phrases() { }
}
