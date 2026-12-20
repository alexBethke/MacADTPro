#!/bin/sh

set -eu

hmount_tool=$1
hcopy_tool=$2
hdel_tool=$3
humount_tool=$4
python_tool=$5
set_bundle_bit_script=$6
disk_image=$7
application_file=$8
bundled_application_file=$9

"$python_tool" "$set_bundle_bit_script" \
    "$application_file" "$bundled_application_file"
"$hmount_tool" "$disk_image"
trap '"$humount_tool" >/dev/null 2>&1 || true; rm -f "$bundled_application_file"' \
    EXIT HUP INT TERM
"$hdel_tool" ':MacADTPro'
"$hcopy_tool" -m "$bundled_application_file" ':MacADTPro'
"$humount_tool"
rm -f "$bundled_application_file"
trap - EXIT HUP INT TERM
