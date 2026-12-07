#include "States.h"
#include <cmath>

namespace lnd
{
namespace
{
const StateInfo infos[numStates] = {
    { "W**D", u8"дым", 0xffd6e04a, 432.0f,
      { u8"Первая тяга. Звук теплее и шире, плечи опустились.",
        u8"Накрыло. Трек замедлился, бас обволакивает, слышно каждую деталь.",
        u8"Волны. Звук дышит и плывёт вокруг головы, эхо тонет в дыму.",
        u8"Растворение. Время тянется, ревер огромный, грани между звуками стёрлись.",
        u8"Космос. Всё замедлилось до предела, хвост бесконечный, ты внутри трека." } },
    { "L**N", u8"фиолетовый сироп", 0xffa23cf5, 432.0f,
      { u8"Первый глоток. Всё чуть медленнее и ниже, бас тяжелеет.",
        u8"Тянется. Трек замедлился, голос ниже, всё густое, как сироп.",
        u8"Screwed. Темп ползёт, звук тягучий, фразы цепляются друг за друга.",
        u8"Chopped. Куски трека спотыкаются и повторяются, тело приросло к дивану.",
        u8"Дно стакана. Всё растянуто до предела, звук вязкий и бесконечный." } },
    { "V***A", u8"градус", 0xffc8102e, 440.0f,
      { u8"Первая рюмка. Чуть теплее и мягче, настроение пошло.",
        u8"Разогрелся. Звук слегка покачивается, ноты плывут.",
        u8"Шатает. Панорама гуляет, ритм запинается, всё мутное.",
        u8"Вертолёты. Высота плывёт во все стороны, звук икает и спотыкается.",
        u8"В хлам. Мир качается, звук глухой и разваливается на куски." } },
    { "L*D", u8"узоры", 0xffff4fa3, 432.0f,
      { u8"Начинается. Звук слегка переливается, края мерцают.",
        u8"Узоры. Тембры перетекают друг в друга, фейзер рисует спирали.",
        u8"Дыхание стен. Звук сдвигается по частоте, всё живое и плывёт.",
        u8"Распад. Эхо закручивается в спирали, пространство бесконечное.",
        u8"Растворение эго. Ты и есть звук, он течёт во все стороны сразу." } },
    { "M***Y", u8"эйфория", 0xffd4566f, 444.0f,
      { u8"Приход. Звук ярче, бас плотнее, хочется двигаться.",
        u8"Разгон. Всё качает в такт, стерео распахнулось.",
        u8"Эйфория. Каждый удар бочки накрывает волной, всё блестит.",
        u8"Любовь ко всему. Звук огромный, сияющий, пульсирует телом.",
        u8"Пик. Ослепительно ярко, всё дышит в бит, тебя разрывает." } },
    { "X***X", u8"вата", 0xffd81b8c, 432.0f,
      { u8"Мягко. Острые углы сгладились, всё стало спокойнее.",
        u8"Ватно. Высокие ушли, звук плотный и тёплый, как под одеялом.",
        u8"Тяжесть. Всё медленнее и глуше, музыка где-то рядом, но не здесь.",
        u8"Под водой. Звук далёкий, сжатый, время вязкое.",
        u8"Отключка. Остался только тёплый гул и тянущиеся хвосты." } },
    { "ORIGIN", u8"авторский", 0xffc8ff3c, 432.0f,
      { u8"Сдвиг. Звук чуть отъехал назад, края начали мерцать.",
        u8"Обратная гравитация. Куски трека разворачиваются и летят назад.",
        u8"Спираль. Звук бесконечно сползает вниз и не может упасть.",
        u8"Петля. Время перемоталось, эхо отвечает раньше, чем ты сказал.",
        u8"Исток. Трек разобран и собран заново задом наперёд вокруг тебя." } },
};
} // namespace

const StateInfo& stateInfo (int index)
{
    return infos[juce::jlimit (0, numStates - 1, index)];
}

juce::String stateDisplayName (int index)
{
    if (index < 0)
        return "Clean";
    return "Lindoned " + juce::String (stateInfo (index).name);
}

int stageForDose (float dose01)
{
    if (dose01 <= 0.0005f)
        return 0;
    return juce::jlimit (1, numStages, (int) std::ceil (dose01 * (float) numStages - 0.001f));
}

juce::String stageDescription (int stateIndex, float dose01)
{
    if (stateIndex < 0)
        return juce::String::fromUTF8 (u8"Без пресета звук проходит как есть. Выбери состояние слева.");
    const auto stage = stageForDose (dose01);
    if (stage == 0)
        return juce::String::fromUTF8 (u8"Трезвый. Звук чистый, как есть. Крути DOSE.");
    return juce::String::fromUTF8 (stateInfo (stateIndex).stages[stage - 1]);
}

EngineParams makeParams (int stateIndex, float dose01, float tuningHz)
{
    const float d = juce::jlimit (0.0f, 1.0f, dose01);
    auto e = EngineParams::neutral();
    if (stateIndex < 0)
        return e;

    // amount that grows from 0 to target
    auto A = [d] (float target, float curve = 1.0f) { return target * std::pow (d, curve); };
    // linear interpolation from neutral value to target
    auto L = [d] (float from, float to, float curve = 1.0f) { return from + (to - from) * std::pow (d, curve); };
    // logarithmic interpolation (frequencies)
    auto F = [d] (float from, float to, float curve = 1.0f) { return from * std::pow (to / from, std::pow (d, curve)); };

    switch ((State) juce::jlimit (0, numStates - 1, stateIndex))
    {
        case State::Green:
            e[Pitch] = A (-4.0f, 1.4f);
            e[Wow] = A (0.35f, 1.2f);
            e[WowRate] = 0.6f;
            e[LpHz] = F (20000.0f, 4500.0f, 0.9f);
            e[LowShelfDb] = A (6.0f, 0.8f);
            e[HighShelfDb] = A (-4.0f);
            e[Drive] = A (0.2f, 1.5f);
            e[PhaserMix] = A (0.35f, 1.3f);
            e[PhaserRate] = 0.08f;
            e[ChorusMix] = A (0.2f);
            e[ChorusRate] = 0.3f;
            e[EchoMix] = A (0.3f, 1.2f);
            e[EchoFb] = L (0.3f, 0.6f);
            e[EchoBeats] = 1.5f;
            e[EchoToneHz] = F (6000.0f, 2500.0f);
            e[ReverbMix] = A (0.55f, 0.9f);
            e[ReverbSize] = L (1.0f, 1.6f);
            e[ReverbDecay] = L (2.0f, 9.0f, 1.3f);
            e[ReverbDamp] = L (0.3f, 0.6f);
            e[Width] = L (1.0f, 1.7f);
            e[PanDepth] = A (0.35f, 1.5f);
            e[PanRate] = 0.07f;
            e[Breathe] = A (0.6f, 1.2f);
            e[BreatheRate] = 0.12f;
            break;

        case State::Alco:
            e[Pitch] = A (-0.8f, 1.5f);
            e[Wow] = A (0.5f);
            e[WowRate] = 1.1f;
            e[Drunk] = A (1.0f, 1.2f);
            e[LpHz] = F (20000.0f, 6000.0f);
            e[HighShelfDb] = A (-3.0f);
            e[LowShelfDb] = A (2.0f);
            e[Drive] = A (0.15f);
            e[EchoMix] = A (0.2f, 1.5f);
            e[EchoFb] = L (0.3f, 0.45f);
            e[EchoBeats] = 0.75f;
            e[EchoToneHz] = 3500.0f;
            e[ReverbMix] = A (0.3f);
            e[ReverbDecay] = L (2.0f, 3.0f);
            e[Stutter] = A (0.25f, 2.0f);
            e[Width] = L (1.0f, 1.2f);
            e[PanDepth] = A (0.6f, 1.2f);
            e[PanRate] = 0.25f;
            e[Breathe] = A (0.3f);
            e[BreatheRate] = 0.2f;
            break;

        case State::Pills:
            e[Pitch] = A (-3.0f, 1.3f);
            e[Wow] = A (0.2f);
            e[WowRate] = 0.4f;
            e[LpHz] = F (20000.0f, 2200.0f, 0.8f);
            e[LowShelfDb] = A (4.0f);
            e[HighShelfDb] = A (-8.0f, 0.8f);
            e[Comp] = A (0.8f, 0.8f);
            e[Drive] = A (0.1f);
            e[ChorusMix] = A (0.15f);
            e[ChorusRate] = 0.2f;
            e[ReverbMix] = A (0.5f);
            e[ReverbSize] = L (1.0f, 1.3f);
            e[ReverbDecay] = L (2.0f, 6.0f);
            e[ReverbDamp] = L (0.3f, 0.8f);
            e[Width] = L (1.0f, 0.8f);
            e[Breathe] = A (0.4f);
            e[BreatheRate] = 0.06f;
            e[GainDb] = A (-3.0f);
            break;

        case State::Molly:
            e[HpHz] = F (20.0f, 40.0f);
            e[LowShelfDb] = A (5.0f);
            e[HighShelfDb] = A (5.0f);
            e[Drive] = A (0.35f);
            e[Comp] = A (0.5f);
            e[Pump] = A (0.7f, 0.8f);
            e[ChorusMix] = A (0.3f);
            e[ChorusRate] = 0.8f;
            e[PhaserMix] = A (0.15f);
            e[PhaserRate] = 0.25f;
            e[EchoMix] = A (0.25f, 1.3f);
            e[EchoFb] = L (0.3f, 0.5f);
            e[EchoBeats] = 0.5f;
            e[EchoToneHz] = 9000.0f;
            e[ReverbMix] = A (0.35f);
            e[ReverbSize] = L (1.0f, 1.4f);
            e[ReverbDecay] = L (2.0f, 4.0f);
            e[ReverbDamp] = L (0.3f, 0.15f);
            e[Width] = L (1.0f, 1.8f);
            e[PanDepth] = A (0.2f);
            e[PanRate] = 0.5f;
            e[GainDb] = A (1.5f);
            break;

        case State::Trip:
            e[Pitch] = A (-1.0f, 1.5f);
            e[ShiftHz] = L (0.5f, 3.0f);
            e[ShiftMix] = A (0.5f, 1.2f);
            e[PhaserMix] = A (0.6f, 0.8f);
            e[PhaserRate] = 0.15f;
            e[ChorusMix] = A (0.4f);
            e[ChorusRate] = 0.35f;
            e[Wow] = A (0.3f);
            e[WowRate] = 0.5f;
            e[HighShelfDb] = A (2.0f);
            e[EchoMix] = A (0.4f, 1.2f);
            e[EchoFb] = L (0.3f, 0.7f);
            e[EchoBeats] = 1.5f;
            e[EchoToneHz] = 5000.0f;
            e[ReverbMix] = A (0.5f);
            e[ReverbSize] = L (1.0f, 1.8f);
            e[ReverbDecay] = L (2.0f, 12.0f, 1.3f);
            e[Width] = L (1.0f, 1.9f);
            e[PanDepth] = A (0.5f);
            e[PanRate] = 0.11f;
            e[Breathe] = A (0.7f);
            e[BreatheRate] = 0.18f;
            e[Stutter] = A (0.08f, 2.0f);
            break;

        case State::Lean:
            // drugged & slowed: pitched-down slow-mo, syrupy low end, muffled top, huge washed reverb
            e[Pitch] = A (-6.0f, 1.0f);
            e[Wow] = A (0.3f, 1.2f);
            e[WowRate] = 0.3f;
            e[Drunk] = A (0.25f, 1.8f);
            e[LpHz] = F (20000.0f, 3000.0f, 0.8f);
            e[HpHz] = F (20.0f, 30.0f);
            e[LowShelfDb] = A (6.0f, 0.8f);
            e[HighShelfDb] = A (-6.0f);
            e[Drive] = A (0.18f);
            e[Comp] = A (0.4f);
            e[ChorusMix] = A (0.3f);
            e[ChorusRate] = 0.18f;
            e[EchoMix] = A (0.3f, 1.2f);
            e[EchoFb] = L (0.3f, 0.55f);
            e[EchoBeats] = 1.0f;
            e[EchoToneHz] = F (4000.0f, 1800.0f);
            e[ReverbMix] = A (0.6f, 0.8f);
            e[ReverbSize] = L (1.0f, 1.6f);
            e[ReverbDecay] = L (2.0f, 9.0f, 1.2f);
            e[ReverbDamp] = L (0.3f, 0.7f);
            e[Stutter] = A (0.2f, 2.2f);
            e[Width] = L (1.0f, 1.5f);
            e[PanDepth] = A (0.2f);
            e[PanRate] = 0.05f;
            e[Breathe] = A (0.35f);
            e[BreatheRate] = 0.07f;
            e[GainDb] = A (-1.5f);
            break;

        case State::Origin:
            // reverse-chop gravity + barber-pole frequency-shift spiral
            e[Pitch] = A (-2.0f, 1.5f);
            e[Drunk] = A (0.2f, 1.5f);
            e[Flutter] = A (0.15f);
            e[LpHz] = F (20000.0f, 9000.0f);
            e[HpHz] = F (20.0f, 60.0f);
            e[LowShelfDb] = A (3.0f);
            e[HighShelfDb] = A (-2.0f);
            e[Drive] = A (0.15f, 1.3f);
            e[Comp] = A (0.45f);
            e[ShiftHz] = L (-1.5f, -4.0f);
            e[ShiftMix] = A (0.45f, 1.2f);
            e[EchoMix] = A (0.35f);
            e[EchoFb] = L (0.35f, 0.6f);
            e[EchoBeats] = 0.75f;
            e[EchoToneHz] = F (7000.0f, 2800.0f);
            e[ReverbMix] = A (0.5f, 0.9f);
            e[ReverbSize] = L (1.0f, 1.5f);
            e[ReverbDecay] = L (2.0f, 7.0f);
            e[ReverbDamp] = L (0.3f, 0.5f);
            e[Stutter] = A (0.35f, 1.3f);
            e[StutGrid] = 4.0f;
            e[StutRepeats] = 2.0f;
            e[StutReverse] = 0.75f;
            e[Width] = L (1.0f, 1.7f);
            e[PanDepth] = A (0.3f);
            e[PanRate] = 0.11f;
            e[Pump] = A (0.25f, 2.0f);
            e[GainDb] = A (-1.5f);
            break;

        case State::Count:
            break;
    }

    float hz = tuningHz;
    float tuningAmount = 1.0f;
    if (hz <= 0.0f)
    {
        hz = stateInfo (stateIndex).defaultTuningHz;
        tuningAmount = juce::jmin (1.0f, d * 4.0f);
    }
    e[Pitch] += tuningAmount * 12.0f * std::log2 (hz / 440.0f);

    return e;
}
} // namespace lnd
