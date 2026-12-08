#ifndef __LIB_V_BLUEZ_DLL_H__
#define __LIB_V_BLUEZ_DLL_H__

#include "macros.h"
#include "vbluez-gatt.h"
#include "vbluez-commands.h"


typedef struct vbluez
{
    vbluez_profile **profiles;
    int8_t profiles_count;
    int8_t active_profile; 

    // Internal data use by program should not need to touch normally
    struct {
        sd_bus *bus;
        mac_t mac_address; // System macaddress
    } internal;

} vbluez_t;

/**
 * @brief Creates new object will not call vbluez_init(vbluez_t *bluez)
 * 
 * @param ret the vbluez_t object pointer to hold teh value
 * @return 0 on success else failure;
 */
int vbluez_new(vbluez_t **ret);

/**
 * Initialize the blues instance and starts the service
 *  
 *  * Connects to DBUS 
 *  * Creates Objects for BlueZ GATT Tree of services, characteristics and descriptors
 *  * Creates Object for BlueZ Advertisement
 *  * Registers BlueZ GATT application 
 *  * Registers advertisement
 * @param[in,out] bluez object will initialize the dbus connections for bluez and vbluez
 * @returns 0 on success
 */
int vbluez_init(vbluez_t *bluez);


/**
 *  Calls unregister functions in reverse order
 *  frees only .internal objects that where allocated as part of init.
 *  Closes the dbus connection
 */
void vbluez_destroy(vbluez_t *bluez);

/**
 * Calls free on all pointers in vbluez_t structure
 * 
 * @note This function can be called with `_cleanup_(vbluez_free_p)`
 * 
 * @brief This function will 
 * - call vbluez_destroy
 * - free all profiles
 * - free bluez object
 * @param[in,out] bluez object that will be deallocated 
 */
void vbluez_free(vbluez_t *bluez);
DEFINE_FREE_P_FN(vbluez_t, vbluez_free)
#define _cleanup_vbluez_ _cleanup_(vbluez_free_p)


/**
 * Activate profile by index
 * 
 * @param[in,out] vbluez will update internal data and active profile
 * @param[in] index of profile to activate
 * 
 * @returns negative on error or index of profile 
 */

int8_t vbluez_activate_profile(vbluez_t *vbluez, int8_t index);
/**
 * Activate profile by name
 * 
 * @param[in,out] vbluez The vbluez instance to update (modifies internal data and active profile).
 * @param[in] name of profile->name must match case
 * 
 * @returns negative on error or index of profile 
 */

int8_t vbluez_activate_profile_by_name(vbluez_t *vbluez, const char *name);

/**
 * Deactivate a profile
 * @param[in,out] vbluez will update internal data and remove active profile
 */
void vbluez_deactivate_profile(vbluez_t *vbluez);

/**
 * @brief Adds a profile to the vbluez instance.
 *
 * @note Ownership of @p profile is transferred to the @p vbluez instance, and 
 *       deallocation will be handled via vbluez_free(). It is recommended to use 
 *       vbluez_profile_new() for allocation. You can also use 
 *       vbluez_macaddress_from_string() to set `macaddress_t`:
 * @code{.c}
 * vbluez_profile *profile;
 * vbluez_profile_new(&profile);
 * vbluez_macaddress_from_string("B6:13:21:54:4F:F6", profile->macaddress);
 * @endcode
 *
 * @note Calls vbluez_profile_validate() before adding the profile.
 *
 * @param[in,out] vbluez  The vbluez instance to update (modifies internal data and active profile).
 * @param[in]     profile The profile to add (ownership is transferred to @p vbluez).
 *
 * @return The index of the added profile on success, or a negative error code on failure.
 */
int8_t vbluez_add_profile(vbluez_t *vbluez, vbluez_profile *profile);

vbluez_profile *vbluez_get_active_profile(const vbluez_t *vbluez);

/**
 * Returns the first fd for the active profile
 * 
 * @returns fd on success -ENOTCONN on error
 */
int vbluez_get_active_notify_fd(const vbluez_t *vbluez);

/**
 * Returns the first fd for the active profile
 * 
 * @returns fd on success -ENOTCONN on error
 */
int vbluez_get_active_write_fd(const vbluez_t *vbluez);

#endif
