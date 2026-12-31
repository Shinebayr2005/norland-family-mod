#!/bin/sh
# draws the icons and writes them into src/icons.h; needs Pillow
set -e; cd "$(dirname "$0")"; T=$(mktemp -d)
for k in born garrison two veteran orphan family; do py -3.12 origin_icons.py $k "$(cygpath -m "$T")/$k.png"; done
py -3.12 - "$(cygpath -m "$T")" > ../src/icons.h <<'P'
import sys
print('/* made by art/make_icons_h.sh; do not edit */')
for k in ('born','garrison','two','veteran','orphan','family'):
    b=open(sys.argv[1]+'/%s.png'%k,'rb').read()
    print('static const unsigned char icon_%s[%d]={%s};'%(k,len(b),','.join(map(str,b))))
P
rm -r "$T"
