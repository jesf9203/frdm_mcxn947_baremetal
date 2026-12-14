/*
 * Versión del firmware. Sale del archivo VERSION del repo (0.0.0-local en
 * builds locales; CI lo reescribe en cada release con semantic-release).
 */
#ifndef VERSION_H
#define VERSION_H

#include "version_generated.h"

/* "frdm_mcxn947_baremetal v1.2.3". Queda en la flash: se puede leer con el
 * depurador (símbolo g_fw_version) o con `strings` sobre el .bin. */
extern const char g_fw_version[];

#endif /* VERSION_H */
