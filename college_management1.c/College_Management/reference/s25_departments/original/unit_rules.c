#include "unit.h"
#include <stdio.h>
#include <string.h>
int unit_validate_date(const char *s) { return s && strlen(s)==10 && s[4]=='-' && s[7]=='-'; }
