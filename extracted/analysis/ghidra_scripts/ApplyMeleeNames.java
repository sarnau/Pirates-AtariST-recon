// Names from analysis/land_and_melee.md (sword fight and land battle). Applied 2026-11-22.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.symbol.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;

public class ApplyMeleeNames extends GhidraScript {
    void fn(long a, String n, String c) throws Exception {
        Function f = getFunctionAt(toAddr(a));
        if (f == null) { println("no function at " + Long.toHexString(a)); return; }
        f.setName(n, SourceType.USER_DEFINED);
        if (c != null) f.setComment(c);
    }
    void lab(long a, String n, String c) throws Exception {
        Address ad = toAddr(a);
        Symbol s = getSymbolAt(ad);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(n, SourceType.USER_DEFINED);
        else createLabel(ad, n, true, SourceType.USER_DEFINED);
        if (c != null) setEOLComment(ad, c);
    }
    public void run() throws Exception {
        fn(0x2C7A2L, "MeleeStepExit", "melee: empty function jumped to when MeleeStep ends (land_and_melee.md)");
        fn(0x1D302L, "GetUnitTileEffect", "terrain effect of the tile under a ship or land unit: 0 clear, 1 cover, 2 swamp, 3 water (gTileEffect)");
        lab(0x3A078L, "gFencingMoves", "Data 1: 16-byte joystick map + 39 fencing states x 24 bytes");
        lab(0x3E52AL, "gMoveHistory_gLandUnits", "melee: 16 player state codes (AI replays them); land battle: 8 units x 16 bytes");
        lab(0x3E9BCL, "gEngineResult", "event/result byte of the melee and land-battle engines");
        lab(0x3820CL, "gVblCount", "incremented every VBL");
        lab(0x381B4L, "gSamplePlaying", "set while a digitised sample plays");
        lab(0x3D776L, "gSpriteX", "sprite slot x positions");
        lab(0x3D786L, "gSpriteY", "sprite slot y positions");
        lab(0x3E48EL, "gSpriteFrame", "sprite slot images");
        lab(0x3A48EL, "gSpriteAttr", "sprite slot attributes");
    }
}
