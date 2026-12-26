#include "Style.h"

#include <cstdlib>

namespace cat {

const std::vector<Style> &builtinStyles()
{
    static const std::vector<Style> all = [] {
        std::vector<Style> l;
        // Each character starts from Midnight and changes what differs.
        const auto add = [&l](const char *id, const char *name) -> Style & {
            Style s;
            s.id = id;
            s.name = name;
            l.push_back(s);
            return l.back();
        };
        add("midnight", "Midnight");
        {
            Style &s = add("marmalade", "Marmalade");
            s.pattern = Pattern::tabby; s.fur = "F08C2E"; s.fur2 = "B9531A"; s.eye = "FFFFFF"; s.pupil = "1A1210"; s.pupilSize = 0.84f; s.inner = "F6B07A";
        }
        {
            Style &s = add("tuxedo", "Tuxedo");
            s.pattern = Pattern::tuxedo; s.fur = "17181C"; s.fur2 = "FBFAF6"; s.eye = "8CCB5E"; s.pupil = "0B0B0B"; s.pupilSize = 0.7f; s.outline = "D9DCE3"; s.inner = "E9A7A7"; s.nose = true; s.accessory = Accessory::bow;
        }
        {
            Style &s = add("calico", "Calico");
            s.pattern = Pattern::patches; s.fur = "FBF5EA"; s.fur2 = "E58A3A"; s.eye = "5B9E6B"; s.pupil = "171310"; s.pupilSize = 0.74f; s.outline = "C9BBA6"; s.inner = "F2B6AC"; s.nose = true;
        }
        {
            Style &s = add("siamese", "Siamese");
            s.pattern = Pattern::points; s.fur = "EFE2CC"; s.fur2 = "4A382F"; s.eye = "6FB6E8"; s.pupil = "14202B"; s.pupilSize = 0.62f; s.inner = "6B5145";
        }
        {
            Style &s = add("smoke", "Smoke");
            s.pattern = Pattern::tabby; s.fur = "8E97A3"; s.fur2 = "59626F"; s.eye = "F2D24B"; s.pupil = "15181C"; s.pupilSize = 0.66f; s.inner = "C8A3A6"; s.nose = true; s.accessory = Accessory::collar; s.chub = 1.1f;
        }
        {
            Style &s = add("fox", "Fox");
            s.animal = Animal::fox; s.pattern = Pattern::tuxedo; s.fur = "E2642B"; s.fur2 = "FFF6EA"; s.eye = "2A1712"; s.pupil = "1A0E0A"; s.pupilSize = 0.9f; s.eyeSize = 0.85f; s.inner = "3A2019"; s.nose = true; s.ears = 1.05f; s.tail = 1.05f; s.fluff = 2.6f; s.word = "YIP!";
        }
        {
            Style &s = add("bunny", "Bunny");
            s.animal = Animal::bunny; s.fur = "FFF9F3"; s.fur2 = "F3DCD3"; s.eye = "3A2B2B"; s.pupil = "241919"; s.pupilSize = 0.9f; s.outline = "D9C6BF"; s.inner = "F6B8BE"; s.nose = true; s.accent = "F08CA0"; s.word = "SQUEAK!";
        }
        {
            Style &s = add("bear", "Bear");
            s.animal = Animal::bear; s.fur = "8A5A3A"; s.fur2 = "D9B48C"; s.eye = "20130C"; s.pupil = "160C07"; s.pupilSize = 0.9f; s.eyeSize = 0.8f; s.inner = "D9B48C"; s.nose = true; s.chub = 1.18f; s.word = "ROAR!";
        }
        {
            Style &s = add("puppy", "Puppy");
            s.animal = Animal::dog; s.pattern = Pattern::patches; s.fur = "FFF4E2"; s.fur2 = "A86A3D"; s.eye = "2A1B12"; s.pupil = "1B110B"; s.pupilSize = 0.9f; s.outline = "CDB79C"; s.inner = "A86A3D"; s.nose = true; s.accessory = Accessory::collar; s.accessoryColor = "3E8EDE"; s.word = "WOOF!";
        }
        add("santa", "Santa Paws").accessory = Accessory::santa;
        return l;
    }();
    return all;
}

V4 colour(const std::string &hex)
{
    const long v = std::strtol(hex.c_str(), nullptr, 16);
    return {float(v >> 16 & 255) / 255.0f, float(v >> 8 & 255) / 255.0f, float(v & 255) / 255.0f, 1};
}

} // namespace cat
