#include "env/Conditions.h"

#include <cmath>
#include "SXC/Api/sxc_conditions.h"
#include "SXC/Api/sxc_cover.h"
#include "climate/Climate.h"
#include "env/Fields.h"
#include "env/Marks.h"
#include "env/Shelter.h"
#include "wxl/sdk.hpp"

namespace ia::conditions {
    namespace {
        bool g_running = false;
        int g_moisture = -1, g_snow = -1;

        bool Field(int& handle, const char* name, const float pos[3], float& out) {
            if (handle < 0) {
                handle = fields::Find(name);
            }

            return handle >= 0 && fields::Sample(handle, pos, out);
        }

        wxl_bool WXL_CALL Answer(void*, const sxc_condition_query* q, float* out) {
            if (!g_running || !q || !out || q->struct_size < sizeof(sxc_condition_query)) {
                return WXL_FALSE;
            }

            const float pos[3] = { q->position.x, q->position.y, q->position.z };
            float v = 0.0f;

            switch (q->input) {
                case SXC_CONDITION_OPEN_SKY:
                    v = shelter::Openness(pos);
                    break;
                case SXC_CONDITION_AIR_TEMPERATURE:
                    // TODO(climate Next 1): WMO areas and an interior climate (q->flags & SXC_CONDITION_FLAG_INTERIOR).
                    v = climate::Temperature(climate::At(pos[0], pos[1])).total;
                    break;
                case SXC_CONDITION_GROUND_TEMPERATURE: {
                    float air = 0.0f;

                    if (!fields::GroundTemperature(pos, v, air)) {
                        return WXL_FALSE;   // off the grid: the client takes the air's
                    }

                    break;
                }
                case SXC_CONDITION_GROUND_MOISTURE:
                    if (!Field(g_moisture, "moisture", pos, v)) {
                        return WXL_FALSE;
                    }

                    break;
                case SXC_CONDITION_HUMIDITY:
                    v = climate::At(pos[0], pos[1]).humidity;
                    break;
                case SXC_CONDITION_FOGGINESS:
                    v = climate::At(pos[0], pos[1]).fogginess;
                    break;
                case SXC_CONDITION_SNOW_DEPTH:
                    if (!Field(g_snow, "snow", pos, v)) {
                        return WXL_FALSE;
                    }

                    break;
                case SXC_CONDITION_SEASON: {
                    const climate::Clock& clock = climate::Now();

                    if (!clock.valid) {
                        return WXL_FALSE;
                    }

                    // The place's seasons shifted by its offset (6 = flipped): month 6 there feels like July.
                    v = std::fmod(clock.yearFraction * 12.0f - climate::At(pos[0], pos[1]).seasonOffset, 12.0f);
                    v = v < 0.0f ? v + 12.0f : v;
                    break;
                }
                case SXC_CONDITION_DAYLIGHT:
                    v = climate::SunNow().daylight;
                    break;
                case SXC_CONDITION_BURN:
                    v = marks::At(pos, SXC_MARK_BURN);
                    break;
                case SXC_CONDITION_FROST:
                    v = marks::At(pos, SXC_MARK_FROST);
                    break;
                default:
                    return WXL_FALSE;
            }

            *out = v;
            return WXL_TRUE;
        }

        const sxc_conditions_api* Api() {
            static const sxc_conditions_api* s_api =
                wxl::Host() ? static_cast<const sxc_conditions_api*>(wxl::Host()->get_service(SXC_CONDITIONS_SERVICE, SXC_CONDITIONS_SERVICE_VERSION)) : nullptr;
            return s_api;
        }
    }

    void Register() {
        if (const sxc_conditions_api* api = Api()) {
            api->set_provider(Answer, nullptr);
        }
    }

    void SetRunning(bool running) {
        g_running = running;
    }
}
