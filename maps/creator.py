#!/usr/bin/env python3
# 创建空白地图脚本
import numpy as np
from PIL import Image

# 地图参数
width = 2000   # 像素宽度
height = 2000  # 像素高度
resolution = 0.05  # 分辨率 (米/像素)

# 生成随机地图：背景自由空间(255)，随机点/形状作为障碍(0)，少量未知(128)
map_data = np.full((height, width), 255, dtype=np.uint8)

# # 随机噪声障碍
# obstacle_prob = 0.02
# mask = np.random.rand(height, width) < obstacle_prob
# map_data[mask] = 0

# # 随机矩形障碍
# num_rects = 120
# for _ in range(num_rects):
#     w = np.random.randint(5, 200)
#     h = np.random.randint(5, 200)
#     x = np.random.randint(0, width - w)
#     y = np.random.randint(0, height - h)
#     map_data[y:y+h, x:x+w] = 0

# # 随机圆形障碍
# num_circles = 60
# yy, xx = np.ogrid[:height, :width]
# for _ in range(num_circles):
#     r = np.random.randint(10, 150)
#     cx = np.random.randint(r, width - r)
#     cy = np.random.randint(r, height - r)
#     circle = (yy - cy)**2 + (xx - cx)**2 <= r*r
#     map_data[circle] = 0

# # 少量未知区域
# num_unknown = 30
# for _ in range(num_unknown):
#     w = np.random.randint(20, 300)
#     h = np.random.randint(20, 300)
#     x = np.random.randint(0, width - w)
#     y = np.random.randint(0, height - h)
#     map_data[y:y+h, x:x+w] = 128

# 保存为PGM文件
img = Image.fromarray(map_data, mode='L')
img.save('blank_space.pgm')

print(f"Created blank map: {width}x{height} pixels")
print(f"Real world size: {width*resolution}x{height*resolution} meters")