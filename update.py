# 执行git status | grep modified | awk '{print $2}' | xargs echo

import subprocess
import os

command = "git status | grep modified | awk '{print $2}'"
def getModifiedFiles():
    # 获取git status命令的输出
    process = subprocess.Popen(command, shell=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)

    # 获取输出结果
    stdout, stderr = process.communicate()

    # 将输出结果转换为str
    stdout = stdout.decode('utf-8')

    # 将输出结果转换为list
    list = stdout.split('\n')

    # 去除最后一个空元素
    list.pop()

    return list[1:]

# main
if __name__ == '__main__':
    files = getModifiedFiles()
    for f in files:
        # print(f)
        cmd = f'scp {f} liujun@192.168.6.66:/home/liujun/work/inuros2.bit/{f}'
        os.system(cmd)
