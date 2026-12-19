#include "core/AppEvents.h"

AppEvents &AppEvents::instance()
{
    static AppEvents e;
    return e;
}
