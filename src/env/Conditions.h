// The provider behind the client's curves (sxc.conditions, kb: particle-editor Next 1): open sky (the shelter ray),
// the climate's temperature, humidity, fogginess and season, the fields' ground temperature, moisture and snow, the
// sun's daylight and the ground's burn and frost marks - at any world position the client asks about.
#pragma once

namespace ia::conditions {
    // Once the tables and fields exist (OnReady): hands the provider to the client.
    void Register();

    // Whether the environment runs this frame (off with the mod, outside the world): the provider answers "unknown"
    // otherwise and the client takes its neutral values.
    void SetRunning(bool running);
}
