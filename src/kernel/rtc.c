#include "../include/rtc.h"
#include "../include/kernel.h"

#define CMOS_ADDRESS 0x70
#define CMOS_DATA 0x71

static uint8_t read_cmos(uint8_t reg) {
  outb(CMOS_ADDRESS, reg);
  return inb(CMOS_DATA);
}

static int bcd_to_binary(uint8_t val) {
  return ((val / 16) * 10) + (val & 0xF);
}

void rtc_init(void) {
  // Enable NMI and set register
  outb(CMOS_ADDRESS, 0x0B);
  uint8_t prev = inb(CMOS_DATA);
  outb(CMOS_ADDRESS, 0x0B);
  outb(CMOS_DATA, prev | 0x02); // 24-hour mode
}

void rtc_get_time(rtc_time_t *time) {
  time->second = bcd_to_binary(read_cmos(0x00));
  time->minute = bcd_to_binary(read_cmos(0x02));
  time->hour = bcd_to_binary(read_cmos(0x04));
  time->day = bcd_to_binary(read_cmos(0x07));
  time->month = bcd_to_binary(read_cmos(0x08));
  time->year = 2000 + bcd_to_binary(read_cmos(0x09));
}

static void int_to_str(int num, char *str, int width) {
  int i = width - 1;
  while (i >= 0) {
    str[i] = '0' + (num % 10);
    num /= 10;
    i--;
  }
  str[width] = '\0';
}

void rtc_get_timestamp(char *buffer) {
  rtc_time_t time;
  rtc_get_time(&time);

  char year_str[5], month_str[3], day_str[3];
  char hour_str[3], min_str[3], sec_str[3];

  int_to_str(time.year, year_str, 4);
  int_to_str(time.month, month_str, 2);
  int_to_str(time.day, day_str, 2);
  int_to_str(time.hour, hour_str, 2);
  int_to_str(time.minute, min_str, 2);
  int_to_str(time.second, sec_str, 2);

  // Format: "YYYY-MM-DD HH:MM:SS"
  kstrcpy(buffer, year_str);
  kstrcat(buffer, "-");
  kstrcat(buffer, month_str);
  kstrcat(buffer, "-");
  kstrcat(buffer, day_str);
  kstrcat(buffer, " ");
  kstrcat(buffer, hour_str);
  kstrcat(buffer, ":");
  kstrcat(buffer, min_str);
  kstrcat(buffer, ":");
  kstrcat(buffer, sec_str);
}
