/* OC-0262: functions declared extern "C" in a header keep C linkage at
 * their definition, which need not repeat extern "C". */
#ifndef API_H
#define API_H
#ifdef __cplusplus
extern "C" {
#endif
int api_version(void);
int api_parse(const char *text);
#ifdef __cplusplus
}
#endif
#endif
