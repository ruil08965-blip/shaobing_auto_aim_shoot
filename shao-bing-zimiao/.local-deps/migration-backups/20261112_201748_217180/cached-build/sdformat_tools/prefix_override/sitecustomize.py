import sys
if sys.prefix == '/usr':
    sys.real_prefix = sys.prefix
    sys.prefix = sys.exec_prefix = '/home/z/.cache/shaobing/f8083f5c128d7174/install/sdformat_tools'
