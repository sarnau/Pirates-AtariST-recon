// AnimGroup (0x13C bytes, gAnimGroups[30]): field comments checked against every user - ParseAnimGroupHeader,
// AnimateScenes, RunAnimScript, the AnimCmd_* handlers (assembly behind gAnimCmdTable, 0x2365C..0x2388A),
// DrawAnimFrame and StopAnimsInRect.
//   x / y / width / height  the frames' box: position inside the picture (DrawAnimFrame adds gScenePosH/V) and size
//   running     1 = animated (AnimateScenes steps only running == 1); StopAnimsInRect sets 0 when a rect overlaps the box
//   scrollH/V   wrap-around offsets: '>' scrollH - 1 (wraps -1 -> width - 1), '<' + 1 (width -> 0); '_' / '^' the same
//               for scrollV with height. Non-zero: DrawAnimFrame draws the frame rotated by them in 4 CopyBits pieces
//   speed / accum  AnimateScenes (every 6th VBL): accum += speed; when accum > 255: accum -= 256 and one RunAnimScript
//               step (at most one per tick)
//   firstFrame  index of the group's frame 0 in gAnimFrames ([0] = background): frame n = gAnimFrames[firstFrame + n]
//   unused14    cleared by ParseAnimGroupHeader, never read
//   level       nesting depth of '(' in the script (0..19, not checked): '(' + 1, ')' / '|' - 1, NUL resets to 0;
//               RunAnimScript keeps it in D4 and stores it back at the end of a step
//   repeat[20]  per level: remaining repeats. Digits N set N - 1 for the next command; a step starts by re-running the
//               command at pos[level] while repeat[level] > 0 (decrementing); ')' with repeat > 0 jumps back to the '('
//   pos[20]     per level: script position - the frame letter last drawn (a step resumes after it), or for an outer
//               level the '(' that opened the inner one
//   script[252] the animation script, NUL-terminated (ParseAnimGroupHeader; the length is not checked)
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;

public class ApplyAnimGroupFields extends GhidraScript {
    static final String[][] FIELDS = {
        {"x", "frames' left inside the picture; DrawAnimFrame draws at gScenePosH + x"},
        {"y", "frames' top inside the picture; DrawAnimFrame draws at gScenePosV + y"},
        {"width", "frame width in pixels"},
        {"height", "frame height in pixels"},
        {"running", "1 = animated (AnimateScenes steps only these); StopAnimsInRect sets 0 when a rect overlaps the box"},
        {"scrollH", "wrap-around offset 0..width-1: '>' - 1 (wraps to width-1), '<' + 1 (wraps to 0); DrawAnimFrame rotates the frame by it"},
        {"scrollV", "wrap-around offset 0..height-1: '_' - 1 (wraps to height-1), '^' + 1 (wraps to 0)"},
        {"speed", "added to accum every animation tick (AnimateScenes, every 6th VBL)"},
        {"accum", "when > 255: -= 256 and one RunAnimScript step (at most one per tick)"},
        {"firstFrame", "index of frame 0 in gAnimFrames ([0] = background); frame n = gAnimFrames[firstFrame + n]"},
        {"unused14", "cleared by ParseAnimGroupHeader, never read"},
        {"level", "'(' nesting depth 0..19 (not checked): '(' + 1, ')' / '|' - 1, NUL -> 0; stored back after each step"},
        {"repeat", "per level: remaining repeats; digits N set N - 1; a step re-runs pos[level] while > 0; ')' jumps back to '(' while > 0"},
        {"pos", "per level: script position of the frame letter last drawn, or (outer level) of the '(' that opened the inner one"},
        {"script", "animation script, NUL-terminated (letters = frames, digits = repeat, ( | :N ) random, > < _ ^ scroll)"}};

    @Override public void run() throws Exception {
        Structure s = (Structure) currentProgram.getDataTypeManager().getDataType(new CategoryPath("/Pirates"), "AnimGroup");
        if (s == null || s.getLength() != 0x13C) throw new Exception("AnimGroup (0x13C bytes) missing");
        java.util.Map<String, String> m = new java.util.HashMap<>();
        for (String[] f : FIELDS) m.put(f[0], f[1]);
        int n = 0;
        for (DataTypeComponent c : s.getDefinedComponents())
            if (m.containsKey(c.getFieldName())) { c.setComment(m.get(c.getFieldName())); n++; }
        if (n != FIELDS.length) throw new Exception("matched " + n + " of " + FIELDS.length + " fields");
        s.setDescription("Animation group of the current scene (0x13C bytes; gAnimGroups[30]) - ApplyAnimGroups.java / ApplyAnimGroupFields.java");
        println("AnimGroup: " + n + " field comments");
    }
}
