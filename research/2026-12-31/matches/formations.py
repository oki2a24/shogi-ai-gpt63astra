"""戦型ごとの平手からの入口と、先後それぞれの自作の3手ずつの進め方。"""


def _rotate(lines):
    """先手用の駒組みを盤の反対側に移して後手用にする。"""
    return [line.translate(str.maketrans('123456789abcdefghi', '987654321ihgfedcba'))
            for line in lines]


# 相掛かり、角換わりは先後同じ形から、銀の進出や玉の移動を独立に選ぶ。
_DOUBLE = [
    '3i3h 3g3f 3h3g', '3g3f 2i3g 4g4f', '5i5h 3i4h 3g3f', '5i6h 4i5h 3i4h',
    '4i5h 3i4h 4g4f', '9g9f 7i6h 5i6i', '1g1f 3i3h 3g3f', '7i6h 4g4f 3i4h',
]
_EXCHANGE = [
    '3i3h 3g3f 3h3g', '3i4h 4g4f 4h4g', '3g3f 2i3g 3i4h', '5i6h 3i4h 4g4f',
    '1g1f 3i4h 3g3f', '9g9f 5i6h 3i4h', '4g4f 3i3h 3g3f', '4i5h 3i4h 3g3f',
]
# 居飛車側は囲いを急ぐ手と右銀を先に進める手を含める。
_STATIC = [
    '8h7g 7h8h 7i7h', '7i6h 6g6f 6h6g', '5g5f 4i5h 3i4h', '3i4h 5g5f 4h5g',
    '4i5h 8h7g 7h8h', '9g9f 8h7g 7h8h', '3g3f 3i3h 3h3g', '6g6f 8h7g 7h8h',
]
_MINO = [
    '6b7b 7b8b 7a7b', '7a7b 6b7a 9c9d', '9c9d 6b7b 7b8b', '4a5b 6b7b 7b8b',
    '5c5d 6b7b 7b8b', '1c1d 6b7b 7b8b', '6a7b 7a8b 6b7a', '7c7d 6b7b 7b8b',
]

FAMILIES = {
    '相掛かり': ('2g2f 8c8d 2f2e 8d8e 6i7h 4a3b', _DOUBLE, _rotate(_DOUBLE)),
    '角換わり': ('7g7f 8c8d 2g2f 8d8e 8h7g 3c3d 7i6h 2b7g+ 6h7g 3a2b 6i7h 2b3c 2f2e 4a3b',
             _EXCHANGE, _rotate(_EXCHANGE)),
    '矢倉': ('7g7f 8c8d 6g6f 3c3d 7i6h 7a6b 5g5f 5c5d 4i5h 4a3b 6i7h 3a4b 6h7g 4c4d',
           ['2g2f 3i4h 3g3f', '3i4h 2g2f 4h5g', '3g3f 3i3h 3h3g', '8h7i 7i6h 5i6i',
            '5h6g 8h7i 7i6h', '5i6i 5h6g 8h7i', '9g9f 5h6g 8h7i', '1g1f 2g2f 3i4h'],
           ['4b3c 6a5b 5b4c', '6a5b 4b4c 5a4a', '5a4a 4b3c 6a5b', '7c7d 6b7c 8d8e',
            '8d8e 4b3c 6a5b', '1c1d 4b3c 6a5b', '9c9d 6b5c 6a5b', '6b5c 6a5b 4b3c']),
    '横歩取り': ('7g7f 3c3d 2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d 2h2d 8e8f 8g8f 8b8f '
              '2d3d 2b3c 3d3f 8f8d 3f2f 5a5b',
              ['5i5h 3i3h 3g3f', '3i3h 5i6h 3g3f', '3g3f 2i3g 5i5h', '7i6h 5i5h 3i3h',
               'P*8g 5i5h 7i6h', '1g1f 5i5h 3i4h', '4i5h 3i4h 5i6i', '5i6h 3i4h 4i5h'],
              ['3a2b 7a7b 7c7d', '7a7b 7c7d 7b7c', '7c7d 8a7c 7a6b', '6a6b 7a7b 7c7d',
               'P*2c 3a2b 7a6b', '1c1d 3a2b 7a7b', '9c9d 7a7b 7c7d', '7a6b 3a2b 6c6d']),
    '対四間飛車': ('2g2f 3c3d 7g7f 4c4d 2f2e 2b3c 5i6h 8b4b 6h7h 5a6b',
              _STATIC, _MINO),
    '対三間飛車': ('7g7f 3c3d 2g2f 4c4d 2f2e 2b3c 5i6h 8b3b 6h7h 5a6b',
              _STATIC, _MINO),
    '対中飛車': ('2g2f 3c3d 7g7f 4c4d 2f2e 2b3c 5i6h 8b5b 6h7h 5a6b',
             _STATIC, [line for line in _MINO if '4a5b' not in line] + ['3a4b 4b4c 6b7b']),
    '相振り飛車': ('7g7f 3c3d 6g6f 4c4d 2h7h 8b4b 5i4h 5a6b',
              ['4h3h 3h2h 3i3h', '3i3h 4h3i 1g1f', '7f7e 4h3h 3h2h', '6i5h 4h3h 3h2h',
               '7i6h 6h6g 7f7e', '8h7g 7i6h 6h6g', '1g1f 4h3h 3h2h', '9g9f 7f7e 7i6h'],
              _MINO),
}
