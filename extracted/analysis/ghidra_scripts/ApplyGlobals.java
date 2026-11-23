// Batch 7: the remaining DAT_ / PTR_ / SHORT_ globals.
//   Exception vectors: VECTORS (0..0x3FF) as the M68kVectors struct (68000 + Atari ST MFP names).
//   Bogus references are deleted: an immediate (#0x7A9 in Melee), guessed register values (_start 0xBFA/0xBFE,
//     InitMemoryManager 0x48/0x4C/0xFFD974 = *gHeap based, VerifyLoaderVectors 0x802 = the next loop step) and the
//     LZW init loop (0x3A34E..0x3A355, past the tables).
//   Soft-float constants are MWC/DEC doubles (bias 128, hidden .1 bit; 1.0 = 0x4080000000000000), so they get the
//     typedef DecDouble = byte[8] instead of IEEE double; the value is in the EOL comment.
//   0x37D1C is the engines' A5 base (MapVoyageEngine, SeaBattleStep, MeleeStep): (d8,A5,Dn) accesses with A5 + small
//     constant + index. The base lies inside the merchant picture-variant table, which is therefore not typed as an
//     array; the referenced bytes get labels A5_xxx instead of DAT_.
//   Structs: ShipRecord (7 bytes), LogEntry (4), Mission (5), ConsoleLine (Cconrs buffer), FormatCase (6),
//     enum GameFlags (gGameFlags 0x3E4BC).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ApplyGlobals extends GhidraScript {
    DataTypeManager dtm;
    DataType by = ByteDataType.dataType, ch = CharDataType.dataType, sh = ShortDataType.dataType,
        us = UnsignedShortDataType.dataType, sb = SignedByteDataType.dataType, lg = LongDataType.dataType;
    CategoryPath cat = new CategoryPath("/Pirates");

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType vp = new PointerDataType(VoidDataType.dataType, 4, dtm);
        DataType dec = dtm.addDataType(new TypedefDataType(cat, "DecDouble", new ArrayDataType(by, 8, 1, dtm), dtm),
            DataTypeConflictHandler.REPLACE_HANDLER);

        // ---- bogus references ----
        delRefs(0x7A9L); delRefs(0xBFAL); delRefs(0xBFEL); delRefs(0xFFD974L); delRefs(0x802L);
        delRefsFrom(0x48L, "InitMemoryManager"); delRefsFrom(0x4CL, "InitMemoryManager");
        for (long a = 0x3A34EL; a <= 0x3A355L; a++) delRefsFrom(a, "LZW_Decompress");

        // ---- exception vectors ----
        StructureDataType v = new StructureDataType(cat, "M68kVectors", 0, dtm);
        v.setPackingEnabled(false);
        String[] n = new String[256];
        String[] first = {"initialSSP", "initialPC", "busError", "addressError", "illegalInstruction", "zeroDivide", "chk",
            "trapv", "privilegeViolation", "trace", "lineA", "lineF"};
        for (int i = 0; i < first.length; i++) n[i] = first[i];
        n[15] = "uninitializedIrq"; n[24] = "spuriousIrq";
        for (int i = 1; i <= 7; i++) n[24 + i] = "autovector" + i;
        n[26] = "hbl_autovector2"; n[28] = "vbl_autovector4";
        for (int i = 0; i < 16; i++) n[32 + i] = "trap" + i;
        n[33] = "trap1_gemdos"; n[45] = "trap13_bios"; n[46] = "trap14_xbios";
        String[] mfp = {"centronicsBusy", "rs232Dcd", "rs232Cts", "blitter", "timerD", "timerC", "ikbdMidi", "fdcHdc",
            "timerB", "sendError", "sendEmpty", "receiveError", "receiveFull", "timerA", "rs232Ring", "monoDetect"};
        for (int i = 0; i < 16; i++) n[64 + i] = "mfp_" + mfp[i];
        for (int i = 0; i < 256; i++) v.add(vp, 4, n[i] != null ? n[i] : String.format("vec%02X", i), null);
        v.setDescription("68000 exception vectors with Atari ST MFP (0x100..) names - ApplyGlobals.java");
        DataType vt = dtm.addDataType(v, DataTypeConflictHandler.REPLACE_HANDLER);
        global(0x0L, "gVectors", vt, "68000 vector table; VerifyLoaderVectors checks 0x10, 0x24, 0x80, 0x8C, 0x90, 0xBC; the digi player hooks Timer A (0x134)");
        label(0x800L, "gLowMem0800", "VerifyLoaderVectors_A/B fill words from here");

        // ---- disk protection (TEXT) ----
        // 0x1F476 was disassembled as "addi.b #-0xa,D0b" but is the third pair {0x600, 246}; nothing flows into it.
        Instruction bogus = getInstructionAt(toAddr(0x1F476L));
        if (bogus != null) {
            for (Reference r : getReferencesTo(toAddr(0x1F476L))) if (r.getReferenceType().isFlow()) throw new Exception("flow into 0x1F476");
            currentProgram.getListing().clearCodeUnits(toAddr(0x1F476L), toAddr(0x1F479L), false);
        }
        global(0x1F46EL, "diskcheck_extra_sectors", new ArrayDataType(new ArrayDataType(sh, 2, 2, dtm), 3, 4, dtm),
            "{buffer offset, sector}: {0, 247}, {0x400, 245}, {0x600, 246} (Floprd track 79)");
        global(0x1F5A4L, "saved_trace_vector", new ArrayDataType(us, 2, 2, dtm),
            "SaveTraceVector copies vector 0x24 here; [0] = CRC init, [1] = CRC poly of the code CRC");
        global(0x32016L, "gKeyDiskRetried", sh, "set when the first key-disk check failed; OpenResFile then asks for the backup of Disk A too");
        rename(0x37806L, "gKeyDiskPrompt", "PromptInsertDisk text: the original key disk");
        rename(0x3780AL, "gBackupDiskPrompt", "PromptInsertDisk text: the backup copy of Disk A");
        rename(0x3780EL, "gKeyDiskPromptArgs", "PromptInsertDisk second arguments");

        // ---- sound ----
        global(0x2D2ACL, "gSndNoiseBurst", new ArrayDataType(new ArrayDataType(us, 9, 2, dtm), 3, 18, dtm),
            "3 channel records (StartSoundOnChannel1/2...): [1] volume (gDigiVolumeTable), [5] ticks (level >> 3)");
        global(0x38082L, "gSoundStateStart", by, "ClearSoundChannels zeroes 0x38082 .. gSavedConterm (0xF4 bytes)");

        // ---- soft-float constants (TEXT / DATA) ----
        long[] dk = {0x30712L, 0x3071AL, 0x30722L, 0x30820L, 0x30828L, 0x309C8L, 0x309D0L, 0x309D8L, 0x30B82L, 0x30B8AL,
            0x30B92L, 0x30B9AL, 0x30BA2L, 0x37408L, 0x37410L};
        String[] dn = {"kPowZero", "kPow16384", "kPowLog2of10", "kSqrtZero", "kSqrtTwo", "kTwo127", "kTwoHalf", "kTwoSqrt2",
            "kLog10Zero", "kLog10One", "kLog10Sqrt2", "kLog10Half", "kLog10Log10of2", "kModfZero", "kModfOne"};
        for (int i = 0; i < dk.length; i++) global(dk[i], dn[i], dec, "DEC double " + decValue(getLong(toAddr(dk[i]))));
        polyTable(0x37BC6L, "gTwoPolyP", 3, dec);
        polyTable(0x37BDEL, "gTwoPolyQ", 3, dec);
        polyTable(0x37BF6L, "gLog10PolyP", 4, dec);
        polyTable(0x37C16L, "gLog10PolyQ", 4, dec);

        // ---- jump tables / format table ----
        rename(0x31C50L, "gTravelMenuJumpTable", null);
        rename(0x31D58L, "gShowShipsLogJumpTable", null);
        rename(0x31FC8L, "gLoadFileSelectorJumpTable", null);
        rename(0x31FD8L, "gSaveFileSelectorJumpTable", null);
        StructureDataType fc = new StructureDataType(cat, "FormatCase", 0, dtm);
        fc.setPackingEnabled(false);
        fc.add(sh, 2, "conv", "conversion character");
        fc.add(vp, 4, "handler", null);
        fc.setDescription("ExpandFormatArgs conversion table entry - ApplyGlobals.java");
        DataType fct = dtm.addDataType(fc, DataTypeConflictHandler.REPLACE_HANDLER);
        global(0x31FDCL, "gFormatCases", new ArrayDataType(fct, 9, 6, dtm),
            "ExpandFormatArgs: % c d h l n s u, then the default ('%' again)");

        // ---- melee ----
        global(0x32018L, "gMeleePlayerSpriteOfs", new ArrayDataType(new ArrayDataType(sb, 4, 1, dtm), 35, 4, dtm),
            "MeleeStep: per player pose {dx sprite A, dx sprite B, dy A, dy B}");
        global(0x320A4L, "gMeleeOpponentSpriteOfs", new ArrayDataType(new ArrayDataType(sb, 4, 1, dtm), 35, 4, dtm),
            "MeleeStep: per opponent pose {dx sprite A, dx sprite B, dy A, dy B}");
        global(0x376B6L, "gMeleeWeaponColors", new ArrayDataType(us, 3, 2, dtm), "MeleeSetup: Setcolor(10, ..) by enemy weapon");
        global(0x376BCL, "sMeleeSpace", new ArrayDataType(ch, 2, 1, dtm), "\" \"");

        // ---- crt0 / library ----
        global(0x3741AL, "gArgv", new PointerDataType(new PointerDataType(ch, 4, dtm), 4, dtm),
            "_start: argv vector built after the BSS (basepage bss start + length)");

        // ---- screens, palettes, colours ----
        global(0x3741EL, "gCityListColumnX", new ArrayDataType(sh, 4, 2, dtm), "CityInformationScreen: x of the 3 columns (+ end)");
        global(0x37426L, "gCityListNationColors", new ArrayDataType(sh, 5, 2, dtm), "colour index by nation (CityInformationScreen)");
        global(0x37430L, "gTravelMenuPalette", new ArrayDataType(us, 16, 2, dtm), "Setpalette in TravelMenu");
        global(0x37538L, "gStandardPalette", new ArrayDataType(us, 16, 2, dtm), "Setpalette in InitSystem / ClearScreen / ShowTreasureMap");
        global(0x3745CL, "gLandBattleNationColors", new ArrayDataType(us, 4, 2, dtm), "LandBattle: Setcolor(3, ..) by town nation");
        // an earlier run typed 5 entries over gRightClickPulse: restore it (ApplyInputDriver.java)
        global(0x37464L, "gRightClickPulse", sh, "GetSteeringInput: 1 after a right click (gave (0,-1)), next call gives (0,+1)");
        global(0x375E4L, "gNationFlagColors", new ArrayDataType(us, 5, 2, dtm), "Setcolor(13, ..) by nation (4 = pirate: black)");
        // SeaBattle stores &gSeaPanelLayout - A5 in SeaBattleBlock.panelOfs (+0x9C). SeaBattleDrawStatusNumbers draws
        // guns / crew with MoveTo(x, numbersY) + DrawNumberPaddedReg (widths 2 / 3) on the "   guns,     men" lines
        // (CSt#0x8A[10]); SeaBattleStep draws speed / 4 (width 2) after the ship-type names on line speedY.
        StructureDataType sp = new StructureDataType(cat, "SeaPanelLayout", 0, dtm);
        sp.setPackingEnabled(false);
        sp.add(sh, 2, "playerGunsX", "14");
        sp.add(sh, 2, "playerCrewX", "14 + TextWidth(\"   guns, \") (DrawSeaBattlePanel)");
        sp.add(sh, 2, "enemyGunsX", "166");
        sp.add(sh, 2, "enemyCrewX", "166 + the same width");
        sp.add(sh, 2, "playerSpeedX", "130 - 2 * CharWidth('0'): 2 digits right-aligned to x 130");
        sp.add(sh, 2, "enemySpeedX", "282 - 2 * CharWidth('0')");
        sp.add(sh, 2, "numbersY", "176, the guns / men line");
        sp.add(sh, 2, "speedY", "168, the ship-type line");
        // +16..+23: no code, data pointer or A5 offset reaches them (the engine reads +0..+14 only, panelOfs has no
        // other setter). Their shape matches the table: two x values left unset (-1, like the run-time x fields
        // before DrawSeaBattlePanel) and two y values. Neither y (150, 142) is used by any panel drawing.
        sp.add(sh, 2, "unusedX1", "-1, never read");
        sp.add(sh, 2, "unusedX2", "-1, never read");
        sp.add(sh, 2, "unusedY1", "150, never read (just below the panel top at y 147)");
        sp.add(sh, 2, "unusedY2", "142, never read (above the panel, in the sea view)");
        sp.setDescription("sea-battle status panel coordinates (SeaBattleBlock.panelOfs) - ApplyGlobals.java");
        global(0x375EEL, "gSeaPanelLayout", dtm.addDataType(sp, DataTypeConflictHandler.REPLACE_HANDLER),
            "SeaBattleBlock.panelOfs = this - A5; DrawSeaBattlePanel sets the crew and speed x from the text widths; +16..+23 unused");
        global(0x37606L, "sWindSpace", new ArrayDataType(ch, 2, 1, dtm), "\" \" (DrawWindInfo)");
        global(0x37D7AL, "gScreenPort", findType("GrafPort"), "the GrafPort gThePort points to (portBits.baseAddr = screen)");

        // ---- title / setup ----
        global(0x37558L, "gCareerEndInPort", by, "CheckCareerOver: gPartyLocation & LOC_IN_PORT; Retire offers to continue only then");
        global(0x375A4L, "gTitleShown", sh, "TitleMenu: the title sequence ran once");
        global(0x375A6L, "gSetupChoices", new ArrayDataType(new ArrayDataType(by, 4, 1, dtm), 7, 4, dtm),
            "Char setup ids offered by ChooseStartingSetup, [row][4]; 0 = none");
        global(0x375C2L, "sTwoSpaces", new ArrayDataType(ch, 3, 1, dtm), "\"  \" (ChooseStartingSetup)");
        global(0x375C5L, "sNewline", new ArrayDataType(ch, 2, 1, dtm), "\"\\r\" (ChooseStartingSetup)");
        global(0x375C7L, "sAdviceTail", new ArrayDataType(ch, 3, 1, dtm), "\"\\xD3\\r\" (SailingMasterAdvice, PtrAndHand 3 bytes)");

        // ---- BSS: engines, ports, heap ----
        global(0x37CE4L, "gMerchantPictureVariants", new ArrayDataType(by, 2, 1, dtm),
            "[town][2] (84 bytes up to 0x37D38): DrawPictureEx variants of the merchant; not typed as an array because the engine A5 base 0x37D1C lies inside");
        label(0x37D1CL, "gEngineA5Base", "A5 of MapVoyageEngine / SeaBattleStep / MeleeStep; (d8,A5,Dn) accesses show as A5_xxx");
        for (long a = 0x37D1DL; a <= 0x37D33L; a++) if (getReferencesTo(toAddr(a)).length > 0) label(a, String.format("A5_%03X", a - 0x37D1CL), null);
        global(0x37D38L, "gTownPortraitVariants", new PointerDataType(by, 4, dtm),
            "&gPortraitVariants[town]: +0,+1 governor's daughter, +2,+3 governor");
        global(0x37D3CL, "gCareerJmpBuf", new ArrayDataType(lg, 11, 4, dtm), "setjmp in GameMainLoop; CheckCareerOver longjmps with 0xFF");
        global(0x37DEAL, "gTavernPictureVariants", new ArrayDataType(new ArrayDataType(by, 2, 1, dtm), 42, 2, dtm),
            "TavernTellExploits: [town] DrawPictureEx variants");
        global(0x38008L, "gMasterBlocks", findType("Ptr"), "MoreMasters: list of the allocated master-pointer blocks");
        label(0x3835AL, "gLzwPrefix", "LZW_Decompress table (A3)");
        label(0x3935AL, "gLzwSuffix", "LZW_Decompress table (A4)");

        StructureDataType cl = new StructureDataType(cat, "ConsoleLine", 0, dtm);
        cl.setPackingEnabled(false);
        cl.add(by, 1, "maxLen", "0x51");
        cl.add(by, 1, "len", null);
        cl.add(new ArrayDataType(ch, 82, 1, dtm), 82, "text", null);
        cl.setDescription("GEMDOS Cconrs buffer - ApplyGlobals.java");
        global(0x39B5AL, "gConsoleLine", dtm.addDataType(cl, DataTypeConflictHandler.REPLACE_HANDLER), "read() on the console (Cconrs)");
        Data cityData = getDataContaining(toAddr(0x39BC2L));
        if (cityData == null || !cityData.getDataType().getName().equals("CityResource"))   // ApplyCityResource.java
            global(0x39BC2L, "gSilverTrainRoute", new ArrayDataType(by, 16, 1, dtm), "town indices (InitSchedules, AdvanceTreasureRoute)");

        // ---- game state ----
        DataType natW = dtm.getDataType(cat, "NationW"), nat8 = dtm.getDataType(cat, "Nation8");   // ApplyNations.java
        global(0x3A49CL, "gCityNation", natW != null ? natW : sh, "nation of the current town / encountered ship (4 = pirate)");
        global(0x3A4A2L, "gVoyageResume", by,
            "SailVoyage: 0 new voyage (engine reset), 1 restart at the stored position (after a load / put ashore), 2 voyage running");

        StructureDataType sr = new StructureDataType(cat, "ShipRecord", 0, dtm);
        sr.setPackingEnabled(false);
        sr.add(by, 1, "type", "ship type (CSt#11), 8 = fort");
        sr.add(nat8 != null ? nat8 : by, 1, "nation", "0-3, 4 = pirate");
        sr.add(by, 1, "crew", "crew base");
        sr.add(by, 1, "guns", null);
        sr.add(by, 1, "quality", "3-9, > 5 hunter / warship");
        sr.add(by, 1, "gold", "treasure-fleet gold factor (SackTown)");
        sr.add(by, 1, "cargo", null);
        sr.setDescription("7-byte encounter ship record (Main tables) - ApplyGlobals.java");
        DataType srt = dtm.addDataType(sr, DataTypeConflictHandler.REPLACE_HANDLER);
        // once ApplyMainTables.java has typed gMainTables as MainTables, these are its fields and are left alone
        Data mainData = getDataAt(toAddr(0x3A4A4L));
        if (mainData == null || !mainData.getDataType().getName().equals("MainTables")) {
            global(0x3A5A4L, "gNationShipTable", new ArrayDataType(new ArrayDataType(srt, 5, 7, dtm), 4, 35, dtm), "Main+0x100: [nation][5]");
            global(0x3A630L, "gTreasureGalleon", srt, "Main+0x18C");
            global(0x3A637L, "gFortShip", srt, "Main+0x193: filled by AttackTown (type 8, nation, soldiers / 2, 12 * forts guns)");
            global(0x3A63EL, "gTileEffect", new ArrayDataType(by, 16, 1, dtm), "Main+0x19A, by tile char & 15");
            global(0x3A64EL, "gCoastStartPos", new ArrayDataType(new ArrayDataType(by, 2, 1, dtm), 16, 2, dtm), "Main+0x1AA: 16 x (x, y)");
        }
        DataType tileBm = dtm.getDataType(cat, "MapTileBitmap");          // ApplyMapTileBitmaps.java
        global(0x3A6A6L, "gMapTiles", new ArrayDataType(tileBm != null ? tileBm : new ArrayDataType(by, 32, 1, dtm), 72, 32, dtm),
            "Font 16: 8x8 tiles, 32 bytes (4 planes) each; tile 0 = char 'P', the border tiles reach 0x97");
        global(0x3AFDEL, "gPortraitVariants", new ArrayDataType(new ArrayDataType(by, 4, 1, dtm), 42, 4, dtm),
            "[town]: +0,+1 governor's daughter, +2,+3 governor (cleared by NewGovernor)");

        StructureDataType ms = new StructureDataType(cat, "Mission", 0, dtm);
        ms.setPackingEnabled(false);
        ms.add(by, 1, "type", null);
        ms.add(by, 1, "fromTown", null);
        ms.add(by, 1, "targetTown", "low 6 bits in the log parameter");
        ms.add(nat8 != null ? nat8 : by, 1, "nation", null);
        ms.add(findType("CaptainId"), 1, "pirate", null);
        ms.setDescription("governor mission (Missions / MissionReached) - ApplyGlobals.java");
        global(0x3D5A4L, "gMission", dtm.addDataType(ms, DataTypeConflictHandler.REPLACE_HANDLER), null);

        StructureDataType le = new StructureDataType(cat, "LogEntry", 0, dtm);
        le.setPackingEnabled(false);
        le.add(sh, 2, "day", "gDay + 360 * gYearsInEra");
        le.add(by, 1, "type", null);
        le.add(by, 1, "param", null);
        le.setDescription("ship's log entry - ApplyGlobals.java");
        global(0x3D656L, "gLog", new ArrayDataType(dtm.addDataType(le, DataTypeConflictHandler.REPLACE_HANDLER), 64, 4, dtm),
            "AddLogEntry: when full, entries 32..63 move down");

        EnumDataType gf = new EnumDataType(cat, "GameFlags", 1, dtm);
        gf.add("GF_NONE", 0); gf.add("GF_FAMOUS_EXPEDITION", 1); gf.add("GF_LOADED_GAME", 2); gf.add("GF_CONTINUE_CAREER", 4);
        gf.setDescription("gGameFlags bits - ApplyGlobals.java");
        DataType gft = dtm.addDataType(gf, DataTypeConflictHandler.REPLACE_HANDLER);

        global(0x3E4ABL, "gQuizIndex", by, "InitNewCareerRandomState; CheckQuizAnswer starts there");
        global(0x3E4AEL, "gFame", sb, "signed; CSt#6 words, -1 after a disgraced duel");
        DataType rankT = dtm.getDataType(cat, "Rank");                   // ApplyRanks.java
        global(0x3E4B7L, "gRank", new ArrayDataType(rankT != null ? rankT : by, 5, 1, dtm), "rank by nation");
        global(0x3E4BCL, "gGameFlags", gft, "bit 0 famous expedition, bit 1 game loaded (cleared at the first town menu), bit 2 career continued");
        global(0x3E4BFL, "gInformants", by, "GovernorsDaughter");
        global(0x3E4C0L, "gWounds", by, "-1000 points each; limits continuing a career; 8 after a failed quiz");
        global(0x3E4C2L, "gStartDifficulty", by, "TitleMenu: gDifficulty at the start");
        global(0x3E4C3L, "gSavedCityIndex", by, "gCurrentCityIndex kept for the save (TravelMenu / RestoreStateAfterLoad)");
        global(0x3E4C5L, "gTreasureFleetRoutePos", by, "stop index in the treasure-fleet route");
        global(0x3E4C6L, "gSilverTrainRoutePos", by, "stop index in gSilverTrainRoute");
        label(0x3E4E5L, "gNationAlertTownBy1", "gNationAlertTown - 1, indexed by villain->nationPlus1");
        global(0x3E4EAL, "gNationMatrix", new ArrayDataType(new ArrayDataType(by, 4, 1, dtm), 4, 4, dtm), "relations between nations");
        global(0x3E520L, "gLastVisitedCity", sh, "ArriveAtTown: a new town resets the per-visit state");
        global(0x3E522L, "gMerchantGold", us, "merchant purse cached per visit, 0xFFFF = new");
        EnumDataType vf = new EnumDataType(cat, "VisitFlags", 4, dtm);
        vf.add("VF_NONE", 0);
        vf.add("VF_GOVERNOR_DONE", 1);   // VisitGovernor, or a town under 600 citizens: disables "Visit the governor"
        vf.add("VF_TAVERN_DONE", 2);     // VisitTavern: TavernRecruit offers no more men
        vf.add("VF_NO_DIVIDE", 8);       // sneaked into town (crew outside): disables "Divide up the plunder"
        vf.setDescription("gVisitFlags bits; TownMenu: gDisabledChoices = flags & 9 (menu items 0 and 3) - ApplyGlobals.java");
        global(0x3E524L, "gVisitFlags", dtm.addDataType(vf, DataTypeConflictHandler.REPLACE_HANDLER),
            "per-visit flags; ArriveAtTown keeps bits 0-1 (all cleared in a new town), Sneak in sets 2 | 8, at sea / SeaBattle / ResetParty clear all");
        global(0x3E528L, "gLastEncounterDay", sh, "gDay + 360 * gYearsInEra at the last SeaEncounter (ShowShipsLog / VisitTavern)");
        global(0x3E52AL, "gMoveHistory_gLandUnits", new ArrayDataType(findType("LandUnit"), 8, 16, dtm),
            "land battle units; the fencing engine uses the first 16 bytes as its move history");
        DataType tileT = dtm.getDataType(cat, "MapTile");                  // ApplyMapTiles.java
        global(0x3E5AAL, "gScreenTiles", new ArrayDataType(new ArrayDataType(tileT != null ? tileT : ch, 40, 1, dtm), 25, 40, dtm),
            "25 rows x 40 tile chars (MapTile)");

        global(0x3EFCAL, "gEncounterShip", new PointerDataType(srt, 4, dtm), "the encountered ship's record");
        rename(0x31D68L, "gShowShipsLogJumpTable2", null);
        Structure sbb = (Structure) findType("SeaBattleBlock");
        DataTypeComponent po = sbb.getComponentAt(0x9C);
        if (po != null && "panelOfs".equals(po.getFieldName())) po.setComment("&gSeaPanelLayout - A5 (SeaPanelLayout)");
        // GovernorsDaughter: the only other VF_NO_DIVIDE access clears it when she becomes an informant (CStr 0x10F).
        Function gd = getGlobalFunctions("GovernorsDaughter").get(0);
        for (Instruction ins : currentProgram.getListing().getInstructions(gd.getBody(), true))
            if (ins.getMnemonicString().startsWith("andi") && ins.toString().contains(",(0x0003e524)"))
                setEOLComment(ins.getAddress(), "clears VF_NO_DIVIDE: after sneaking in, a daughter turned informant re-enables \"Divide up the plunder\"");
        fixComments();
        println("ok");
    }

    // DAT_xxxxxxxx in comments -> the name now at that address (gVoyageState.encounterParty style for struct fields).
    void fixComments() throws Exception {
        java.util.regex.Pattern pat = java.util.regex.Pattern.compile("DAT_([0-9a-fA-F]{8})");
        Listing L = currentProgram.getListing();
        int[] kinds = {CodeUnit.EOL_COMMENT, CodeUnit.PRE_COMMENT, CodeUnit.POST_COMMENT, CodeUnit.PLATE_COMMENT, CodeUnit.REPEATABLE_COMMENT};
        AddressIterator ai = L.getCommentAddressIterator(currentProgram.getMemory(), true);
        while (ai.hasNext()) {
            Address a = ai.next();
            for (int k : kinds) {
                String c = L.getComment(k, a);
                if (c == null || !c.contains("DAT_")) continue;
                String r = replaceDat(pat, c);
                if (!r.equals(c)) { L.setComment(a, k, r); println("comment " + a + " fixed"); }
            }
        }
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
            String c = f.getComment();
            if (c == null || !c.contains("DAT_")) continue;
            String r = replaceDat(pat, c);
            if (!r.equals(c)) { f.setComment(r); println("function comment " + f.getName() + " fixed"); }
        }
    }

    String replaceDat(java.util.regex.Pattern pat, String c) {
        java.util.regex.Matcher m = pat.matcher(c);
        StringBuffer sb = new StringBuffer();
        while (m.find()) {
            Address a = toAddr(Long.parseLong(m.group(1), 16));
            String n = null;
            Data d = currentProgram.getListing().getDataContaining(a);
            if (d != null) {
                Symbol s = getSymbolAt(d.getAddress());
                if (s != null && !s.getName().startsWith("DAT_")) {
                    n = s.getName();
                    if (!d.getAddress().equals(a)) {
                        Data cpt = d.getPrimitiveAt((int) a.subtract(d.getAddress()));
                        n = cpt != null && cpt.getAddress().equals(a) ? cpt.getComponentPathName() : null;
                    }
                }
            }
            m.appendReplacement(sb, java.util.regex.Matcher.quoteReplacement(n != null ? n : m.group()));
        }
        m.appendTail(sb);
        return sb.toString();
    }

    void polyTable(long at, String name, int count, DataType dec) throws Exception {
        StringBuilder sb = new StringBuilder("DEC doubles {");
        for (int i = 0; i < count; i++) sb.append(i == 0 ? "" : ", ").append(decValue(getLong(toAddr(at + 8L * i))));
        global(at, name, new ArrayDataType(dec, count, 8, dtm), sb.append("}").toString());
    }

    String decValue(long b) {
        int e = (int) ((b >>> 55) & 0xFF);
        if (e == 0) return "0.0";
        long m = (b & ((1L << 55) - 1)) | (1L << 55);
        double v = m / Math.pow(2, 56) * Math.pow(2, e - 128);
        return Double.toString(b < 0 ? -v : v);
    }

    void delRefs(long to) {
        ReferenceManager rm = currentProgram.getReferenceManager();
        for (Reference r : rm.getReferencesTo(toAddr(to))) { rm.delete(r); println("deleted ref " + r.getFromAddress() + " -> " + Long.toHexString(to)); }
    }

    void delRefsFrom(long to, String fn) {
        ReferenceManager rm = currentProgram.getReferenceManager();
        for (Reference r : rm.getReferencesTo(toAddr(to))) {
            Function f = getFunctionContaining(r.getFromAddress());
            if (f != null && f.getName().equals(fn)) { rm.delete(r); println("deleted ref " + r.getFromAddress() + " -> " + Long.toHexString(to)); }
        }
    }

    DataType findType(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType t : l) if (t.getName().equals(n)) return t;
        throw new Exception("type " + n + " not found");
    }

    void name(Address a, String name) throws Exception {
        Symbol s = getSymbolAt(a);
        if (s != null && s.getName().equals(name)) return;
        if (s != null && s.getSource() != SourceType.DEFAULT && s.getSymbolType() == SymbolType.LABEL && !s.getName().startsWith("DAT_")
            && !s.getName().startsWith("PTR_") && !s.getName().startsWith("SHORT_")) { createLabel(a, name, true, SourceType.USER_DEFINED); return; }
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(name, SourceType.USER_DEFINED);
        else createLabel(a, name, true, SourceType.USER_DEFINED);
    }

    void global(long at, String name, DataType t, String comment) throws Exception {
        Address a = toAddr(at), end = a.add(t.getLength() - 1);
        Listing L = currentProgram.getListing();
        if (L.getInstructions(new AddressSet(a, end), true).hasNext()) throw new Exception(name + ": instructions in range");
        if (t.getLength() > 1) for (Symbol s : currentProgram.getSymbolTable().getSymbols(new AddressSet(a.add(1), end), SymbolType.LABEL, true))
            if (s.getSource() != SourceType.DEFAULT && !s.getName().startsWith("DAT_") && !s.getName().startsWith("A5_"))
                println("  note: " + name + " covers " + s.getName() + " @" + s.getAddress());
        L.clearCodeUnits(a, end, false);
        createData(a, t);
        name(a, name);
        if (comment != null) setEOLComment(a, comment);
    }

    void label(long at, String name, String comment) throws Exception {
        name(toAddr(at), name);
        if (comment != null) setEOLComment(toAddr(at), comment);
    }

    void rename(long at, String name, String comment) throws Exception {
        name(toAddr(at), name);
        if (comment != null) setEOLComment(toAddr(at), comment);
    }
}
