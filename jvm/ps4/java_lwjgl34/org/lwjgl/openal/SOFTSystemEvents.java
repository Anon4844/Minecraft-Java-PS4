package org.lwjgl.openal;
/* Changement de sortie audio : notre son n'en a qu'une, on répond « non pris en charge ». */
public class SOFTSystemEvents {
    public static int alcEventIsSupportedSOFT(int evenement, int appareil) { return 0x19DA; }
    public static boolean alcEventControlSOFT(int[] evenements, boolean actif) { return false; }
    public static void alcEventCallbackSOFT(SOFTSystemEventProcI c, long parametre) { }
}
