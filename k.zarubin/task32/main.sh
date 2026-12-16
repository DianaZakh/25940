#!/bin/sh
# сравнение задачи 31 и 32 в 3 раунда.

CC=${CC:-gcc}
CFLAGS=${CFLAGS:-"-Wall -Wextra -O2"}
ROUNDS=${ROUNDS:-3}
SOCK31=/tmp/socket31
SOCK32=/tmp/socket32

SOCKLIBS=
case "$(uname -s)" in
    SunOS) SOCKLIBS="-lsocket -lnsl" ;;
esac

BASE=$(cd "$(dirname "$0")" || exit 1; pwd)
if [ -f "$BASE/srv.c" ] && [ -f "$BASE/../task31/srv.c" ]; then
    DIR32="$BASE"
    DIR31="$BASE/../task31"
elif [ -f "$BASE/31/srv.c" ] && [ -f "$BASE/32/srv.c" ]; then
    DIR31="$BASE/31"
    DIR32="$BASE/32"
else
    echo "Не найдены каталоги 31/ и 32/ с файлом srv.c" >&2
    exit 1
fi

OUTDIR=${TMPDIR:-/tmp}/socket_compare.$$
mkdir -p "$OUTDIR" || exit 1
TIMES="$OUTDIR/times.txt"
: > "$TIMES"

SRV_PID=
cleanup() {
    if [ -n "$SRV_PID" ]; then
        kill "$SRV_PID" 2>/dev/null
        wait "$SRV_PID" 2>/dev/null
    fi
    rm -f "$SOCK31" "$SOCK32"
    rm -rf "$OUTDIR"
}
trap cleanup 0 1 2 3 15

$CC $CFLAGS "$DIR31/srv.c" -o "$OUTDIR/srv31" $SOCKLIBS || exit 1
$CC $CFLAGS -DSOCK_PATH='"/tmp/socket31"' \
    "$DIR32/cl.c" -o "$OUTDIR/cl31" $SOCKLIBS || exit 1

$CC $CFLAGS "$DIR32/srv.c" -o "$OUTDIR/srv32" -lrt -lpthread $SOCKLIBS || exit 1
$CC $CFLAGS "$DIR32/cl.c" -o "$OUTDIR/cl32" $SOCKLIBS || exit 1

if perl -MTime::HiRes=time -e 'printf "%.3f\n", time' >/dev/null 2>&1; then
    USE_PERL=1
else
    USE_PERL=0
fi

now() {
    if [ "$USE_PERL" = 1 ]; then
        perl -MTime::HiRes=time -e 'printf "%.3f\n", time'
    else
        date +%s
    fi
}

run_task() {
    name=$1
    srv_bin=$2
    cl_bin=$3
    sock=$4
    mode=$5
    out="$OUTDIR/${name}_${mode}.out"
    err="$OUTDIR/${name}_${mode}.err"
    rm -f "$sock" "$out" "$err"

    "$srv_bin" > "$out" 2> "$err" &
    SRV_PID=$!
    sleep 1

    t_start=$(now)
    "$cl_bin" a &
    p1=$!
    "$cl_bin" b &
    p2=$!
    "$cl_bin" 1 &
    p3=$!

    wait "$p1"
    wait "$p2"
    wait "$p3"
    t_end=$(now)

    sleep 1
    kill "$SRV_PID" 2>/dev/null
    wait "$SRV_PID" 2>/dev/null
    SRV_PID=

    LAST_TIME=$(nawk -v s="$t_start" -v e="$t_end" 'BEGIN { printf "%.3f", e - s }')
    echo "Вывод:"
    cat "$out"
    printf '\n'
    echo "Время: $LAST_TIME с"
    echo "$name $LAST_TIME" >> "$TIMES"
}

round=1
while [ "$round" -le "$ROUNDS" ]; do
    echo
    echo "Раунд $round/$ROUNDS"

    echo "Задача 31: SYNC (select)"
    run_task 31 "$OUTDIR/srv31" "$OUTDIR/cl31" "$SOCK31" sync
    t31=$LAST_TIME

    echo "Задача 32: ASYNC (aio)"
    run_task 32 "$OUTDIR/srv32" "$OUTDIR/cl32" "$SOCK32" async
    t32=$LAST_TIME

    nawk -v a="$t31" -v b="$t32" \
        'BEGIN { printf "Разница (ASYNC - SYNC): %.3f с\n", b - a }'

    round=$((round + 1))
done

echo
echo "ИТОГ (Всего раундов: $ROUNDS)"
nawk '
{
    sum[$1] += $2
    cnt[$1]++
}
END {
    a = sum["31"] / cnt["31"]
    b = sum["32"] / cnt["32"]
    d = b - a
    printf "Задача 31 (select), среднее: %.3f с\n", a
    printf "Задача 32 (aio), среднее:    %.3f с\n", b
    if (d >= 0)
        printf "Задача 32 медленнее на %.3f с\n", d
    else
        printf "Задача 32 быстрее на %.3f с\n", -d
}
' "$TIMES"
