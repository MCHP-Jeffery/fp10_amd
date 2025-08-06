/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#ifndef __EC_VERSION_H__
#define __EC_VERSION_H__

#define FIX_ROM_LOCATION   0x000C0000   /* RO start from 0xB0000 with length 0x68000 */

#define EC_VERSION_STRING_IDX_MAX     7 /* The max index of the ec version string */

#define EC_VERSION_STRING_0_VALUE     "PHCM_1723_"         /* 0x2000: 10-bytes */
#define EC_VERSION_STRING_1_VALUE     "PHXMAYLILA"         /* 0x200A: 10-bytes */
#define EC_VERSION_STRING_2_VALUE     "2023-12-21"         /* 0x2014: 10-bytes */
#define EC_VERSION_STRING_3_VALUE     "0.0.4"              /* 0x201E:  5-bytes */
#define EC_VERSION_STRING_4_VALUE     "7321 "              /* 0x2023:  5-bytes */
#define EC_VERSION_STRING_5_VALUE     "ac7632b*"           /* 0x2028:  Repository Version; Local changes flag(*|.) */
#define EC_VERSION_STRING_6_VALUE     "111148"             /*          Build time */
#define EC_VERSION_STRING_7_VALUE     "6e8d307db22135f7addf50a2db00c46654e1f457" /* VERSION SHA1SUM */
#define EC_VERSION_U32_MAGIC          0xFE706FD3ul         /* uint32_t magic of SHA1SUM */

#define VERSION_STR(a)                EC_VERSION_STRING_##a##_VALUE
#define VERSION_CHAR(a, b)            *( ((const char *)VERSION_STR(a)) + b )

bool ec_version_checkEcFwVersion(void);
uint8_t ec_version_stringGet(uint8_t ui8String, uint8_t *pui8Buffer, uint8_t ui8Length);
#endif /* __EC_VERSION_H__ */

