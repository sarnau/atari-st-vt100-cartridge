#!/usr/bin/env python3

data = open('VT100.bin','rb').read()

PIXEL_SET = '█︎'
PIXEL_CLEAR = ' '

def drawFont(FONT_OFFSET,FONT_HEIGHT):
	print('Font $%04x %2d' % (FONT_OFFSET,FONT_HEIGHT))
	print('=============')
	firstCh = 32
	lastCh = 128
	width = 8
	lineLen = 16
	gap = 1
	for cindex in range(firstCh,lastCh,lineLen):
		s = ''
		for o in range(0,lineLen):
			st = '$%02x' % (cindex + o)
			s += (st + ' ' * 30)[:width+gap] + ' '
		print(s)
		for row in range(0,FONT_HEIGHT):
			s = ''
			for o in range(0,lineLen):
				bstr = '{:08b}'.format(data[FONT_OFFSET + 256 * row + (cindex + o)])
				st = bstr.replace('1',PIXEL_SET).replace('0',PIXEL_CLEAR)
				s += st + ' ' + ' ' * gap
			print(s)
	print()

drawFont(0x8018,16)
drawFont(0x9018,16)
drawFont(0xa018,8)
drawFont(0xa818,8)
