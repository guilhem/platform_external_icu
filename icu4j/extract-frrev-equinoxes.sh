#!/bin/sh
# © 2026 Unicode, Inc. and others.
# License & terms of use: http://www.unicode.org/copyright.html
# Emit the initializer from the ICU4J prototype for the native calendar.
set -eu
awk '
  /private static final byte\[\] SEPTEMBER_DAY = \{/ { table = 1; next }
  table && /};/ { complete = 1; exit }
  table { sub(/\/\/.*/, ""); print; rows++ }
  END { if (!complete || !rows) exit 1 }
' "$1"
