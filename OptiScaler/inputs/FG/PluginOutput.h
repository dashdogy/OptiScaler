#pragma once

namespace PluginOutput
{
// FG Output None uses the XeFG swapchain only to present the plugin's frames.
// Keep that physical output for the renderer, resize, pacing and teardown.
template <class Input, class Output>
constexpr bool PresentOnly(Input input, Output output, bool withoutFg) noexcept
{
    return input == Input::Plugin && output == Output::XeFG && withoutFg;
}

template <class Input, class Output>
constexpr bool RouteChanged(Input currentInput, Output currentOutput, bool withoutFg,
                            Input requestedInput, Output requestedOutput) noexcept
{
    if (currentInput != requestedInput)
        return true;

    if (PresentOnly(currentInput, currentOutput, withoutFg))
        currentOutput = Output::NoFG;

    // XeFG input to XeFG output passes through the game's own XeFG.
    if (requestedInput == Input::XeFG && requestedOutput == Output::XeFG)
        requestedOutput = Output::NoFG;

    return currentOutput != requestedOutput;
}
}
