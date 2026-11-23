// MeleeRecord (12 bytes): comments refined from every builder (AttackTown, Boarding, Duel, CheckQuizAnswer for the intro
// fight; the mutiny duel goes through Duel) and the consumers Melee / MeleeSetup.
//   The morale fields are per-man strength factors: MeleeSetup splits 47 balance points as
//     playerPoints = 8 + 31 * menP * moraleP / (menP * moraleP + menE * moraleE), enemyPoints = 47 - playerPoints.
//   AttackTown: menP = crew - crewElsewhere (only the flagship after a fort battle), moraleP = rnd(3) + gParty.morale / 2 + 3, menE = soldiers10 * 10 + 5,
//     moraleE = forts + 5, opponent 4, nation = gCityNation, skill 0; afterwards soldiers10 = (menE + 9) / 10.
//   Boarding: menP = crew on the flagship, moraleP = 7 - playerDamage / 16, menE = enemyCrew,
//     moraleE = quality - enemyDamage / 16; a named captain: nation NATION_NONE, opponent = its CaptainId,
//     skill (id & 7) / 3 (1 for a pirate, bit 7); else nation = the ship's, opponent 4, skill (0 & 7) / 3 = 0.
//   Duel: 1 man and morale 9 each side, opponent / nation / skill from the caller, MELEE_DUEL.
//   Intro (CheckQuizAnswer): right answer 100 / 32 vs 20 / 16, wrong 10 / 16 vs 200 / 32; opponent 3, nation 5, skill 0,
//     MELEE_INTRO.
//   Melee: crew fights write the losses back (gParty.crew -= menBefore - menP); a lost crew fight -> CapturedByEnemy;
//   a lost duel -> "disgraced", gFame = -1.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;

public class ApplyMeleeRecordFields extends GhidraScript {
    static final String[][] FIELDS = {
        {"menP", "player's men: town crew - crewElsewhere (after a fort battle only the flagship's men; else all), crew on the flagship (boarding), 1 (duel), 100 / 10 (intro); written back - crew fights lose the difference"},
        {"moraleP", "player's per-man strength factor: playerPoints = 8 + 31 * menP * moraleP / (menP * moraleP + menE * moraleE) of 47. "
            + "Town rnd(3) + morale / 2 + 3, boarding 7 - damage / 16, duel 9, intro 32 / 16"},
        {"menE", "enemy men: soldiers10 * 10 + 5 (town; written back as soldiers10 = (menE + 9) / 10), enemyCrew (boarding), 1 (duel), 20 / 200 (intro)"},
        {"moraleE", "enemy per-man strength factor: forts + 5 (town), quality - damage / 16 (boarding), 9 (duel), 16 / 32 (intro)"},
        {"opponent", "CSt#24 role (0 Guard, 1 Suitor, 2 Mutineer, 3 Enemy captain, 4 Captain); a CaptainId when nation == NATION_NONE "
            + "(named captain: the rank word is dropped unless it is a pirate)"},
        {"nation", "CSt#9 adjective (0 Spanish .. 4 pirate) shown in crew fights; NATION_UNKNOWN (5) = not shown; NATION_NONE (0xFF) = named captain"},
        {"skill", "enemy level, InitBattleStruct's level: MeleeBlock.skill = clamp(skill + gDifficulty - (fencing special), 0, 4). "
            + "Town 0, boarding (gEncounterCaptain & 7) / 3 (0 for an unnamed ship) or 1 for a pirate captain, duel from the caller"},
        {"mode", "MeleeMode: crew (town, boarding: losses written back, lost -> captured), duel (lost -> disgraced, gFame = -1), intro (no menus)"}};

    @Override public void run() throws Exception {
        Structure s = (Structure) currentProgram.getDataTypeManager().getDataType(new CategoryPath("/Pirates"), "MeleeRecord");
        if (s == null || s.getLength() != 12) throw new Exception("MeleeRecord (12 bytes) missing");
        int n = 0;
        for (String[] f : FIELDS)
            for (DataTypeComponent c : s.getDefinedComponents())
                if (f[0].equals(c.getFieldName())) { c.setComment(f[1]); n++; }
        if (n != FIELDS.length) throw new Exception("matched " + n + " of " + FIELDS.length);
        println("MeleeRecord: " + n + " field comments");
    }
}
