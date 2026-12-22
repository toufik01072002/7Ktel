#ifndef SEVENKTEL_SIM_SYSFS_BACKEND_H
#define SEVENKTEL_SIM_SYSFS_BACKEND_H
/* Read the physical SIM-detect attribute without modifying it.
 * Returns 0 and stores exactly 0 or 1 on success; otherwise returns -1.
 */
int ktel_sim_sysfs_read_detect(const char *path, int *value);
#endif
