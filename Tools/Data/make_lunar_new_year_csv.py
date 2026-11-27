# 음력 설(한국 설날)의 양력 날짜표 CSV(Data/ELB_LunarNewYear.csv)를 천문 계산으로 만든다.
# 에디터 없이 일반 Python으로 실행한다: python Tools/Data/make_lunar_new_year_csv.py [--check-only]
#
# 계산 방법 (Jean Meeus, Astronomical Algorithms)
# - 동지가 들어 있는 음력 달이 11월이다. 11월은 동지 날짜와 같거나 그 전의 마지막 합삭(초하루)에 시작한다.
# - 11월 다음 달이 12월, 그다음 달이 1월이며 1월 1일이 설날이다.
# - 날짜는 한국 표준시 기준이다(1954-03-21 ~ 1961-08-09는 UTC+8:30, 그 밖은 UTC+9).
# - 11월과 12월 사이에 윤달이 끼는 해(1920~2026년에는 없음)는 12월에 대한(태양 황경 300도)이 들어 있는지로 검사해 멈춘다.
# 알려진 설날 날짜와 대조해 하나라도 다르면 CSV를 쓰지 않고 실패한다.

import math
import os
import sys

FIRST_YEAR = 1920
LAST_YEAR = 2026
OUTPUT_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Data", "ELB_LunarNewYear.csv")

# 대조용으로 알려진 한국 설날(양력). 1997년은 중국 춘절(2월 7일)과 하루 다르다.
KNOWN_DATES = {
    1950: (2, 17), 1960: (1, 28), 1970: (2, 6), 1980: (2, 16), 1985: (2, 20), 1990: (1, 27),
    1995: (1, 31), 1996: (2, 19), 1997: (2, 8), 1998: (1, 28), 1999: (2, 16), 2000: (2, 5),
    2001: (1, 24), 2002: (2, 12), 2003: (2, 1), 2004: (1, 22), 2005: (2, 9), 2006: (1, 29),
    2007: (2, 18), 2008: (2, 7), 2009: (1, 26), 2010: (2, 14), 2011: (2, 3), 2012: (1, 23),
    2013: (2, 10), 2014: (1, 31), 2015: (2, 19), 2016: (2, 8), 2017: (1, 28), 2018: (2, 16),
    2019: (2, 5), 2020: (1, 25), 2021: (2, 12), 2022: (2, 1), 2023: (1, 22), 2024: (2, 10),
    2025: (1, 29), 2026: (2, 17),
}


def sin_deg(x):
    return math.sin(math.radians(x))


def cos_deg(x):
    return math.cos(math.radians(x))


def delta_t_seconds(year):
    """지구 자전 보정 ΔT(초)의 근사값 (NASA 다항식)."""
    if year < 1941:
        t = year - 1920
        return 21.20 + 0.84493 * t - 0.076100 * t ** 2 + 0.0020936 * t ** 3
    if year < 1961:
        t = year - 1950
        return 29.07 + 0.407 * t - t ** 2 / 233 + t ** 3 / 2547
    if year < 1986:
        t = year - 1975
        return 45.45 + 1.067 * t - t ** 2 / 260 - t ** 3 / 718
    if year < 2005:
        t = year - 2000
        return 63.86 + 0.3345 * t - 0.060374 * t ** 2 + 0.0017275 * t ** 3 + 0.000651814 * t ** 4 + 0.00002373599 * t ** 5
    t = year - 2000
    return 62.92 + 0.32217 * t + 0.005589 * t ** 2


def jd_to_date(jd):
    """율리우스일을 (연, 월, 일)로 바꾼다."""
    jd += 0.5
    z = int(jd)
    f = jd - z
    if z < 2299161:
        a = z
    else:
        alpha = int((z - 1867216.25) / 36524.25)
        a = z + 1 + alpha - int(alpha / 4)
    b = a + 1524
    c = int((b - 122.1) / 365.25)
    d = int(365.25 * c)
    e = int((b - d) / 30.6001)
    day = int(b - d - int(30.6001 * e) + f)
    month = e - 1 if e < 14 else e - 13
    year = c - 4716 if month > 2 else c - 4715
    return year, month, day


def korea_utc_offset_days(jd_ut):
    year, month, day = jd_to_date(jd_ut)
    if (1954, 3, 21) <= (year, month, day) <= (1961, 8, 9):
        return 8.5 / 24
    return 9.0 / 24


def to_korea_date(jde):
    """역학시(JDE)를 한국 표준시 날짜로 바꾼다."""
    year = jd_to_date(jde)[0]
    jd_ut = jde - delta_t_seconds(year) / 86400.0
    return jd_to_date(jd_ut + korea_utc_offset_days(jd_ut))


def new_moon_jde(k):
    """k번째 합삭(2000년 1월 기준)의 JDE. Meeus 49장."""
    t = k / 1236.85
    jde = (2451550.09766 + 29.530588861 * k + 0.00015437 * t ** 2
           - 0.000000150 * t ** 3 + 0.00000000073 * t ** 4)
    e = 1 - 0.002516 * t - 0.0000074 * t ** 2
    m = 2.5534 + 29.10535670 * k - 0.0000014 * t ** 2 - 0.00000011 * t ** 3
    mp = (201.5643 + 385.81693528 * k + 0.0107582 * t ** 2 + 0.00001238 * t ** 3
          - 0.000000058 * t ** 4)
    f = (160.7108 + 390.67050284 * k - 0.0016118 * t ** 2 - 0.00000227 * t ** 3
         + 0.000000011 * t ** 4)
    om = 124.7746 - 1.56375588 * k + 0.0020672 * t ** 2 + 0.00000215 * t ** 3

    correction = (
        -0.40720 * sin_deg(mp)
        + 0.17241 * e * sin_deg(m)
        + 0.01608 * sin_deg(2 * mp)
        + 0.01039 * sin_deg(2 * f)
        + 0.00739 * e * sin_deg(mp - m)
        - 0.00514 * e * sin_deg(mp + m)
        + 0.00208 * e * e * sin_deg(2 * m)
        - 0.00111 * sin_deg(mp - 2 * f)
        - 0.00057 * sin_deg(mp + 2 * f)
        + 0.00056 * e * sin_deg(2 * mp + m)
        - 0.00042 * sin_deg(3 * mp)
        + 0.00042 * e * sin_deg(m + 2 * f)
        + 0.00038 * e * sin_deg(m - 2 * f)
        - 0.00024 * e * sin_deg(2 * mp - m)
        - 0.00017 * sin_deg(om)
        - 0.00007 * sin_deg(mp + 2 * m)
        + 0.00004 * sin_deg(2 * mp - 2 * f)
        + 0.00004 * sin_deg(3 * m)
        + 0.00003 * sin_deg(mp + m - 2 * f)
        + 0.00003 * sin_deg(2 * mp + 2 * f)
        - 0.00003 * sin_deg(mp + m + 2 * f)
        + 0.00003 * sin_deg(mp - m + 2 * f)
        - 0.00002 * sin_deg(mp - m - 2 * f)
        - 0.00002 * sin_deg(3 * mp + m)
        + 0.00002 * sin_deg(4 * mp)
    )

    planetary = [
        (0.000325, 299.77 + 0.107408 * k - 0.009173 * t ** 2),
        (0.000165, 251.88 + 0.016321 * k),
        (0.000164, 251.83 + 26.651886 * k),
        (0.000126, 349.42 + 36.412478 * k),
        (0.000110, 84.66 + 18.206239 * k),
        (0.000062, 141.74 + 53.303771 * k),
        (0.000060, 207.14 + 2.453732 * k),
        (0.000056, 154.84 + 7.306860 * k),
        (0.000047, 34.52 + 27.261239 * k),
        (0.000042, 207.19 + 0.121824 * k),
        (0.000040, 291.34 + 1.844379 * k),
        (0.000037, 161.72 + 24.198154 * k),
        (0.000035, 239.56 + 25.513099 * k),
        (0.000023, 331.55 + 3.592518 * k),
    ]
    correction += sum(coefficient * sin_deg(angle) for coefficient, angle in planetary)
    return jde + correction


SOLSTICE_TERMS = [
    (485, 324.96, 1934.136), (203, 337.23, 32964.467), (199, 342.08, 20.186),
    (182, 27.85, 445267.112), (156, 73.14, 45036.886), (136, 171.52, 22518.443),
    (77, 222.54, 65928.934), (74, 296.72, 3034.906), (70, 243.58, 9037.513),
    (58, 119.81, 33718.147), (52, 297.17, 150.678), (50, 21.02, 2281.226),
    (45, 247.54, 29929.562), (44, 325.15, 31555.956), (29, 60.93, 4443.417),
    (18, 155.12, 67555.328), (17, 288.79, 4562.452), (16, 198.04, 62894.029),
    (14, 199.76, 31436.921), (12, 95.39, 14577.848), (12, 287.11, 31931.756),
    (12, 320.81, 34777.259), (9, 227.73, 1222.114), (8, 15.45, 16859.074),
]


def december_solstice_jde(year):
    """그해 동지(12월)의 JDE. Meeus 27장."""
    y = (year - 2000) / 1000.0
    jde0 = 2451900.05952 + 365242.74049 * y - 0.06223 * y ** 2 - 0.00823 * y ** 3 + 0.00032 * y ** 4
    t = (jde0 - 2451545.0) / 36525
    w = 35999.373 * t - 2.47
    delta_lambda = 1 + 0.0334 * cos_deg(w) + 0.0007 * cos_deg(2 * w)
    s = sum(a * cos_deg(b + c * t) for a, b, c in SOLSTICE_TERMS)
    return jde0 + 0.00001 * s / delta_lambda


def sun_longitude(jde):
    """태양의 겉보기 황경(도). Meeus 25장 저정밀 식, 오차 약 0.01도."""
    t = (jde - 2451545.0) / 36525
    l0 = 280.46646 + 36000.76983 * t + 0.0003032 * t ** 2
    m = 357.52911 + 35999.05029 * t - 0.0001537 * t ** 2
    c = ((1.914602 - 0.004817 * t - 0.000014 * t ** 2) * sin_deg(m)
         + (0.019993 - 0.000101 * t) * sin_deg(2 * m) + 0.000289 * sin_deg(3 * m))
    omega = 125.04 - 1934.136 * t
    return (l0 + c - 0.00569 - 0.00478 * sin_deg(omega)) % 360


def days_index(date):
    """날짜 비교용 일련번호."""
    year, month, day = date
    return year * 10000 + month * 100 + day


def month11_start_k(solstice_year):
    """solstice_year년 동지가 들어 있는 음력 11월이 시작하는 합삭 번호 k."""
    solstice_jde = december_solstice_jde(solstice_year)
    solstice_date = to_korea_date(solstice_jde)

    # 동지 날짜와 같거나 그 전의 마지막 합삭을 찾는다.
    k = math.floor((solstice_jde - 2451550.09766) / 29.530588861) + 1
    while days_index(to_korea_date(new_moon_jde(k))) > days_index(solstice_date):
        k -= 1
    while days_index(to_korea_date(new_moon_jde(k + 1))) <= days_index(solstice_date):
        k += 1
    return k


def has_major_term(start_jde, end_jde):
    """합삭 사이 한 달 안에 중기(태양 황경이 30도의 배수가 되는 때)가 있는지."""
    return math.floor(sun_longitude(start_jde) / 30) != math.floor(sun_longitude(end_jde) / 30)


def lunar_new_year(year):
    """year년 설날의 양력 (월, 일)."""
    k = month11_start_k(year - 1)

    # 이번 11월부터 다음 11월까지 13달이면 윤달이 있는 해다. 윤달은 중기가 없는 첫 달이다.
    # 11월은 동지를 품고 있으므로, 12월에 중기가 없으면 12월 뒤가 윤달이 되어 설날이 한 달 밀린다.
    is_leap_period = month11_start_k(year) - k == 13
    if is_leap_period and not has_major_term(new_moon_jde(k + 1), new_moon_jde(k + 2)):
        raise RuntimeError("{}년: 12월 뒤에 윤달이 들어가는 해라 자동 계산을 멈춥니다.".format(year))

    seollal = to_korea_date(new_moon_jde(k + 2))
    if seollal[0] != year:
        raise RuntimeError("{}년: 계산한 설날이 다른 해입니다: {}".format(year, seollal))
    return seollal[1], seollal[2]


def main():
    check_only = "--check-only" in sys.argv[1:]
    results = {year: lunar_new_year(year) for year in range(FIRST_YEAR, LAST_YEAR + 1)}

    mismatches = [(year, known, results[year]) for year, known in KNOWN_DATES.items() if results[year] != known]
    for year, known, computed in mismatches:
        print("불일치 {}: 알려진 날짜 {}/{}, 계산 {}/{}".format(year, known[0], known[1], computed[0], computed[1]))
    if mismatches:
        print("대조 실패 {}건. CSV를 쓰지 않습니다.".format(len(mismatches)))
        return 1
    print("알려진 날짜 {}개와 모두 일치".format(len(KNOWN_DATES)))

    if check_only:
        return 0

    lines = ["---,Year,Month,Day"]
    lines += ["{0},{0},{1},{2}".format(year, month, day) for year, (month, day) in sorted(results.items())]
    with open(OUTPUT_PATH, "w", encoding="utf-8", newline="\n") as output:
        output.write("\n".join(lines) + "\n")
    print("작성: {} ({}행)".format(os.path.normpath(OUTPUT_PATH), len(results)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
