#pragma once

#include "core/Models.h"

class ProfileRepository
{
public:
    // Always returns a profile (defaults if somehow missing).
    static fb::Profile get(qint64 userId);
    static bool save(const fb::Profile &profile);   // only ever writes profile.userId's row
};
