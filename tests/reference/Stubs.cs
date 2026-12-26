// What the original files need from the parts of the app that the comparison leaves out.
static class Lang
{
    public static string L(string key, params string[] fill) => key;
}

enum Plaything { none, any, yarn, mouse, feather, fish }

static class Toys
{
    public static Plaything Pick(this Plaything p) => p;
    public static bool Happy(this Plaything p, float t) => false;
    public static void Pose(this Plaything p, ref Pose pose, float t) { }
}
