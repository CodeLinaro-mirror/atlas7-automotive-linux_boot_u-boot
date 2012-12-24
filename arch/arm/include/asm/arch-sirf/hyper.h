#ifndef _SIRF_HYPER_H
#define _SIRF_HYPER_H

#ifdef CONFIG_SIRF_HYERVISOR
extern void save_context(void);
extern voide restore_context(void);
#else
static inline void save_context(void) {}
static inline void restore_context(void) {}
#endif

#endif
