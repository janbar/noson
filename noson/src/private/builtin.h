/*
 *      Copyright (C) 2014-2023 Jean-Luc Barriere
 *
 *  This Program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2, or (at your option)
 *  any later version.
 *
 *  This Program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; see the file COPYING.  If not, write to
 *  the Free Software Foundation, 51 Franklin Street, Fifth Floor, Boston,
 *  MA 02110-1301 USA
 *  http://www.gnu.org/copyleft/gpl.html
 *
 */

#ifndef BUILTIN_H
#define	BUILTIN_H

#if defined __cplusplus
#define __STDC_LIMIT_MACROS
extern "C" {
#endif

#include "local_config.h"

#include <string.h>
#include <stdint.h>
#include <time.h>
#include <stdio.h>
#include <stddef.h>

typedef struct { char data[32]; } BUILTIN_BUFFER;

#define string_to_int64 __str2int64
extern int string_to_int64(const char *str, int64_t *num);

#define string_to_int32 __str2int32
extern int string_to_int32(const char *str, int32_t *num);

#define string_to_int16 __str2int16
extern int string_to_int16(const char *str, int16_t *num);

#define string_to_int8 __str2int8
extern int string_to_int8(const char *str, int8_t *num);

#define string_to_uint32 __str2uint32
extern int string_to_uint32(const char *str, uint32_t *num);

#define string_to_uint16 __str2uint16
extern int string_to_uint16(const char *str, uint16_t *num);

#define string_to_uint8 __str2uint8
extern int string_to_uint8(const char *str, uint8_t *num);

#define string_to_double __str2double
extern int string_to_double(const char *str, double *dbl);

#define string_to_timeout __str2timeout
extern int string_to_timeout(const char *str, unsigned *ms);

#define string_to_size __str2size
extern int string_to_size(const char *str, int64_t *sz);

#define hex_to_num __hex2num
extern int hex_to_num(const char *str, int *num);

#define char_to_hex __charhex
extern void char_to_hex(char c, BUILTIN_BUFFER *str);

#define char_to_uhex __charuhex
extern void char_to_uhex(char c, BUILTIN_BUFFER *str);

#define uint64_to_struhex __uint64uhex
extern unsigned uint64_to_struhex(uint64_t uval, char *buf, unsigned len, int pad);

#define int64_to_strdec __int64strdec
extern unsigned int64_to_strdec(int64_t val, char *buf);

#define int64_to_string(num, pstr) \
  do{(pstr)->data[int64_to_strdec(num, (pstr)->data)]='\0';}while(0)

#define int32_to_string(num, pstr) \
  do{(pstr)->data[int64_to_strdec(num, (pstr)->data)]='\0';}while(0)

#define int16_to_string(num, pstr) \
  do{(pstr)->data[int64_to_strdec(num, (pstr)->data)]='\0';}while(0)

#define int8_to_string(num, pstr) \
  do{(pstr)->data[int64_to_strdec(num, (pstr)->data)]='\0';}while(0)

#define uint64_to_strdec __uint64strdec
extern unsigned uint64_to_strdec(uint64_t uval, char *buf, unsigned len, int pad);

#define uint_to_strdec __uintstrdec
extern unsigned uint_to_strdec(unsigned uval, char *buf, unsigned len, int pad);

#define uint32_to_string(num, pstr) \
  do{(pstr)->data[uint_to_strdec(num, (pstr)->data, 10, 0)]='\0';}while(0)

#define uint16_to_string(num, pstr) \
  do{(pstr)->data[uint_to_strdec(num, (pstr)->data, 5, 0)]='\0';}while(0)

#define uint8_to_string(num, pstr) \
  do{(pstr)->data[uint_to_strdec(num, (pstr)->data, 3, 0)]='\0';}while(0)

#define uint64_to_string(num, pstr) \
  do{(pstr)->data[uint64_to_strdec(num, (pstr)->data, 20, 0)]='\0';}while(0)

#define double_to_string(dbl, pstr) \
  snprintf((pstr)->data, sizeof(BUILTIN_BUFFER), "%.12g", dbl)

#define TIMESTAMP_UTC_LEN (sizeof("YYYY-MM-DDTHH:MM:SSZ") - 1)
#define TIMESTAMP_LEN     (sizeof("YYYY-MM-DDTHH:MM:SS") - 1)
#define DATESTAMP_LEN     (sizeof("YYYY-MM-DD") - 1)
#define INVALID_TIME      (time_t)(0)

#if !HAVE_TIMEGM && !defined(timegm)
#define timegm __timegm
extern time_t timegm(struct tm *utctime_tm);
#endif

#if !HAVE_LOCALTIME_R && !defined(localtime_r)
#define localtime_r __localtime_r
static CC_INLINE struct tm *localtime_r(const time_t *clock, struct tm *result)
{
  struct tm *data;
  if (!clock || !result)
    return NULL;
  data = localtime(clock);
  if (!data)
    return NULL;
  memcpy(result, data, sizeof(*result));
  return result;
}
#endif

#if !HAVE_GMTIME_R && !defined(gmtime_r)
#define gmtime_r __gmtime_r
static CC_INLINE struct tm *gmtime_r(const time_t *clock, struct tm *result)
{
  struct tm *data;
  if (!clock || !result)
    return NULL;
  data = gmtime(clock);
  if (!data)
    return NULL;
  memcpy(result, data, sizeof(*result));
  return result;
}
#endif

#define string_to_time __str2time
extern int string_to_time(const char *str, time_t *time);

#define time_to_iso8601utc __time2iso8601utc
extern void time_to_iso8601utc(time_t time, BUILTIN_BUFFER *str);

#define time_to_iso8601 __time2iso8601
extern void time_to_iso8601(time_t time, BUILTIN_BUFFER *str);

#define time_to_isodate __time2isodate
extern void time_to_isodate(time_t time, BUILTIN_BUFFER *str);

#define time_to_httptime __time2httptime
extern void time_to_httptime(time_t time, BUILTIN_BUFFER *str);

typedef struct { int tz_dir; int tz_hour; int tz_min; char tz_str[8]; } tz_t;
#define time_tz __timetz
extern tz_t *time_tz(time_t time, tz_t* tz);

#ifdef __cplusplus
}
#endif

#endif	/* BUILTIN_H */
