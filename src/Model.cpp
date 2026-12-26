#include "Model.h"

#include "core/Maths.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

#include <algorithm>
#include <cmath>

namespace {

QString folder()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/catcursor");
}

QString stylesFile()
{
    return folder() + QStringLiteral("/styles.json");
}

std::string newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces).toUpper().toStdString();
}

// The field names, and the way each is written, are those of the Mac and Windows styles.json.
const char *const kAnimals[] = {"cat", "fox", "bunny", "bear", "dog", "picture"};
const char *const kAccessories[] = {"none", "collar", "bow", "santa"};
const char *const kPatterns[] = {"solid", "tabby", "tuxedo", "patches", "points", "spots"};

struct Text { const char *key; std::string cat::Style::*field; };
struct Number { const char *key; float cat::Style::*field; };
constexpr Text kTexts[] = {
    {"id", &cat::Style::id}, {"name", &cat::Style::name}, {"fur", &cat::Style::fur}, {"fur2", &cat::Style::fur2},
    {"eye", &cat::Style::eye}, {"pupil", &cat::Style::pupil}, {"outline", &cat::Style::outline}, {"inner", &cat::Style::inner},
    {"accent", &cat::Style::accent}, {"accessoryColor", &cat::Style::accessoryColor}, {"word", &cat::Style::word},
};
constexpr Number kNumbers[] = {
    {"pupilSize", &cat::Style::pupilSize}, {"eyeSize", &cat::Style::eyeSize}, {"outlineWidth", &cat::Style::outlineWidth},
    {"chub", &cat::Style::chub}, {"head", &cat::Style::head}, {"ears", &cat::Style::ears}, {"tail", &cat::Style::tail},
    {"fluff", &cat::Style::fluff},
};

// An enum saved as its name or as its number.
template <size_t N> int readEnum(const QJsonValue &v, const char *const (&names)[N], int fallback)
{
    if (v.isDouble()) {
        const int n = v.toInt(-1);
        return n >= 0 && n < int(N) ? n : fallback;
    }
    const QByteArray name = v.toString().toLatin1();
    for (int i = 0; i < int(N); i++)
        if (name == names[i] || name == QByteArray::number(i))
            return i;
    return fallback;
}

cat::Style fromJson(const QJsonObject &o)
{
    cat::Style s;
    for (const Text &t : kTexts)
        if (o.value(QLatin1String(t.key)).isString())
            s.*t.field = o.value(QLatin1String(t.key)).toString().toStdString();
    for (const Number &n : kNumbers) {
        const double v = o.value(QLatin1String(n.key)).toDouble(double(s.*n.field));
        if (std::isfinite(v))
            s.*n.field = float(std::clamp(v, 0.0, 4.0));
    }
    s.animal = cat::Animal(readEnum(o.value(QLatin1String("animal")), kAnimals, 0));
    s.pattern = cat::Pattern(readEnum(o.value(QLatin1String("pattern")), kPatterns, 0));
    s.accessory = cat::Accessory(readEnum(o.value(QLatin1String("accessory")), kAccessories, 0));
    s.nose = o.value(QLatin1String("nose")).toBool(s.nose);
    if (s.id.empty())
        s.id = newId();
    return s;
}

QJsonObject toJson(const cat::Style &s)
{
    QJsonObject o;
    for (const Text &t : kTexts)
        o.insert(QLatin1String(t.key), QString::fromStdString(s.*t.field));
    for (const Number &n : kNumbers)
        o.insert(QLatin1String(n.key), double(s.*n.field));
    o.insert(QLatin1String("animal"), QLatin1String(kAnimals[int(s.animal)]));
    o.insert(QLatin1String("pattern"), int(s.pattern));
    o.insert(QLatin1String("accessory"), QLatin1String(kAccessories[int(s.accessory)]));
    o.insert(QLatin1String("nose"), s.nose);
    return o;
}

// "Meu Fox", and not "Meu Meu Fox" for a copy of a copy.
std::string copyName(const std::string &name)
{
    return name.rfind("Meu ", 0) == 0 ? name : "Meu " + name;
}

std::string hsb(double h, double s, double b)
{
    h = (h - std::floor(h)) * 6;
    const auto channel = [&](double n) {
        const double k = std::fmod(n + h, 6.0);
        return int(std::lround((b - b * s * std::clamp(std::min(k, 4 - k), 0.0, 1.0)) * 255));
    };
    return QStringLiteral("%1%2%3").arg(channel(5), 2, 16, QLatin1Char('0')).arg(channel(3), 2, 16, QLatin1Char('0'))
        .arg(channel(1), 2, 16, QLatin1Char('0')).toUpper().toStdString();
}

} // namespace

QByteArray Model::look(const cat::Style &style)
{
    QJsonObject o = toJson(style);
    o.remove(QLatin1String("id"));
    o.remove(QLatin1String("name"));
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}

Model::Model(const Asked &asked) : m_settings(Settings::load()), m_asked(asked)
{
    loadStyles();
    // Sliders send many changes: written once they stop.
    m_saving.setSingleShot(true);
    m_saving.setInterval(400);
    connect(&m_saving, &QTimer::timeout, this, &Model::save);
}

Model::~Model()
{
    if (m_saving.isActive())
        save();
}

Settings Model::settings() const
{
    Settings s = m_settings;
    if (!m_asked.style.isEmpty())
        s.style = m_asked.style;
    if (!m_asked.pointer.isEmpty())
        s.pointer = m_asked.pointer;
    if (m_asked.size > 0)
        s.size = m_asked.size;
    return s;
}

void Model::change(const std::function<void(Settings &)> &edit)
{
    const Settings before = settings();
    Settings after = before;
    edit(after);
    // Only what was touched replaces the command line's wishes.
    if (after.style != before.style) { m_settings.style = after.style; m_asked.style.clear(); }
    if (after.pointer != before.pointer) { m_settings.pointer = after.pointer; m_asked.pointer.clear(); }
    if (after.size != before.size) { m_settings.size = after.size; m_asked.size = 0; }
    m_settings.toy = after.toy;
    m_settings.opacity = after.opacity;
    m_settings.soundVolume = after.soundVolume;
    m_settings.enabled = after.enabled;
    m_settings.sounds = after.sounds;
    m_settings.soundTap = after.soundTap;
    m_settings.soundMeow = after.soundMeow;
    m_settings.soundPurr = after.soundPurr;
    m_settings.soundRoll = after.soundRoll;
    m_settings.soundFall = after.soundFall;
    m_settings.hideTyping = after.hideTyping;
    m_settings.naps = after.naps;
    saveSoon();
    Q_EMIT settingsChanged();
}

cat::Style Model::style() const
{
    const std::string id = settings().style.toStdString();
    for (const cat::Style &s : all())
        if (s.id == id)
            return s;
    return cat::builtinStyles().front();
}

std::vector<cat::Style> Model::all() const
{
    std::vector<cat::Style> list = cat::builtinStyles();
    list.insert(list.end(), m_own.begin(), m_own.end());
    return list;
}

bool Model::isBuiltin(const std::string &id) const
{
    const auto &builtins = cat::builtinStyles();
    return std::any_of(builtins.begin(), builtins.end(), [&](const cat::Style &s) { return s.id == id; });
}

void Model::touchStyle()
{
    saveSoon();
    Q_EMIT styleChanged();
}

void Model::select(const QString &id)
{
    m_settings.style = id;
    m_asked.style.clear();
    touchStyle();
}

void Model::edit(const std::function<void(cat::Style &)> &change)
{
    const cat::Style old = style();
    cat::Style s = old;
    change(s);
    if (toJson(s) == toJson(old))
        return;
    if (isBuiltin(old.id)) {
        s.id = newId();
        if (s.name == old.name)
            s.name = copyName(old.name);
        add(std::move(s));
        return;
    }
    for (cat::Style &mine : m_own) {
        if (mine.id == s.id) {
            mine = s;
            touchStyle();
            return;
        }
    }
}

void Model::add(cat::Style style)
{
    const QString id = QString::fromStdString(style.id);
    m_own.push_back(std::move(style));
    m_unsaved = true;
    select(id);
}

void Model::duplicate()
{
    cat::Style s = style();
    s.id = newId();
    s.name = copyName(s.name);
    add(std::move(s));
}

void Model::surprise()
{
    using cat::random;
    const auto pick = [](int n) { return std::min(n - 1, int(random(0, n))); };
    const char *names[] = {"Biscoito", "Pixel", "Mochi", "Miojo", "Waffle", "Picles", "Cometa", "Oliva", "Tofu", "Ziggy"};
    const cat::Animal animals[] = {cat::Animal::cat, cat::Animal::cat, cat::Animal::cat, cat::Animal::fox,
                                   cat::Animal::bunny, cat::Animal::bear, cat::Animal::dog};
    const char *words[] = {"MEOW!", "YIP!", "SQUEAK!", "ROAR!", "WOOF!", "HEY!"};
    cat::Style s;
    s.id = newId();
    s.name = names[pick(10)];
    s.animal = animals[pick(7)];
    s.word = words[int(s.animal)];
    s.pattern = cat::Pattern(pick(6));
    const double h = random(0, 1);
    const bool dark = pick(2) == 0;
    s.fur = hsb(h, random(0.15, 0.7), dark ? random(0.1, 0.35) : random(0.75, 1));
    s.fur2 = hsb(h + random(-0.08, 0.08), random(0.2, 0.7), dark ? random(0.6, 1) : random(0.3, 0.6));
    s.eye = hsb(h + 0.5, 0.65, 0.95);
    s.pupil = "101010";
    s.pupilSize = float(random(0.6, 0.85));
    s.inner = hsb(0.98, 0.3, 0.92);
    s.nose = pick(2) == 0;
    s.accent = s.eye;
    s.accessory = cat::Accessory(pick(4));
    s.accessoryColor = hsb(h + 0.35, 0.75, 0.85);
    s.chub = float(random(0.88, 1.22));
    s.head = float(random(0.9, 1.15));
    s.ears = float(random(0.8, 1.25));
    s.tail = float(random(0.7, 1.2));
    s.fluff = s.animal == cat::Animal::fox ? 2.4f : float(random(0.9, 1.9));
    add(std::move(s));
}

void Model::remove()
{
    const std::string id = style().id;
    if (isBuiltin(id))
        return;
    std::erase_if(m_own, [&](const cat::Style &s) { return s.id == id; });
    m_unsaved = true;
    select(QStringLiteral("midnight"));
}

void Model::loadStyles()
{
    QFile file(stylesFile());
    if (!file.open(QIODevice::ReadOnly))
        return;
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isArray()) {
        // Keep it aside: the next save would write over it.
        QFile::copy(stylesFile(), folder() + QStringLiteral("/styles-unreadable-")
                                      + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMddHHmmss")) + QStringLiteral(".json"));
        return;
    }
    for (const QJsonValue &v : document.array())
        m_own.push_back(fromJson(v.toObject()));
}

void Model::save()
{
    m_saving.stop();
    m_settings.save();
    // The characters are only written once there are some, or some were removed.
    if (m_own.empty() && !m_unsaved && !QFile::exists(stylesFile()))
        return;
    QJsonArray list;
    for (const cat::Style &s : m_own)
        list.append(toJson(s));
    QDir().mkpath(folder());
    QSaveFile file(stylesFile());
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(list).toJson());
        file.commit();
    }
}
