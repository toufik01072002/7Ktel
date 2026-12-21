package org.sevenktel.radiobridge;

public final class SimStateMapperTest {
    private static void expect(int input, String expected) {
        String actual = SimStateMapper.map(input);
        if (!expected.equals(actual)) {
            throw new AssertionError("state " + input + ": expected " +
                    expected + ", got " + actual);
        }
    }

    public static void main(String[] args) {
        expect(0, "error");
        expect(1, "absent");
        expect(2, "pin_required");
        expect(3, "puk_required");
        expect(4, "not_ready");
        expect(5, "ready");
        expect(6, "not_ready");
        expect(7, "error");
        expect(8, "error");
        expect(9, "error");
        expect(99, "error");
        System.out.println("Android SIM state mapping tests passed");
    }
}
