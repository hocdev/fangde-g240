#include "config.h"
#include "cdos-license.h"

typedef struct _CdosLicenseClass
{
    GObjectClass parent_class;
} CdosLicenseClass;

struct _CdosLicense
{
    GObject parent_instance;
};

G_DEFINE_TYPE (CdosLicense, cdos_license, G_TYPE_OBJECT)

static void
cdos_license_class_init (CdosLicenseClass *klass)
{
    g_signal_new ("changed", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST,
                  0, NULL, NULL, NULL, G_TYPE_NONE, 1, G_TYPE_INT);
}

static void
cdos_license_init (CdosLicense *self)
{
    (void) self;
}

CdosLicense *
cdos_license_get_default (void)
{
    static CdosLicense *default_license;

    if (!default_license)
        default_license = g_object_new (cdos_license_get_type (), NULL);

    return default_license;
}

gint
cdos_license_get_status (CdosLicense *license)
{
    (void) license;
    return 1;
}
