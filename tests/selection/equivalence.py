#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compare full CLI results under the old policy, literal scan and indexed implementation."""
from pathlib import Path
import argparse
import json
import random
import subprocess


def catalog(cli):
    output = subprocess.check_output([cli],text=True,input='{"op":"catalog"}\n')
    return json.loads(output)["tools"]


def generate(full):
    rng = random.Random(541824)
    terms = ["🙂","私","a","get","INLET","no","make","链接","七","not","search","the",
             "red","pet","news","a still image","web_search","video","search today",
             "How do I","来一幅","单独","绿茶","現在","查","查找","搜索","画一个","web",
             "翻訳","さくら","動き","画像","調べて","動物","https://example.org/image",
             "页","アニメ","视频","にして","https://example.org/query?q=news#video",
             "tomorrow","今日の","午前","never","offline","文字だけ","do not browse",
             "提示词","rewrite","read this page","\n","\r","\t"," ","\u0000",'—','’','「','」','。']
    for n in range(4096):
        tools=full.copy()
        if n%3 == 0:
            rng.shuffle(tools)
            tools=tools[:1+n%len(full)]
        if n%7 == 0:
            tools += [{**full[-1],"source":"peer","name":"image_generate","pinned":n%2==0},
                      {**full[0],"source":"s2","enabled":False},
                      {"name":"missing","source":"bad"}]
        if n%5 == 0:
            size=rng.choice([0,1,3,4,125,126,127,128,129,131,512,4093,4094,4095,4096,4100,6150])
            edge=rng.choice(terms)
            q=rng.choice([("a"*size)+" "+edge,edge+" "+("あ"*size),("a "*size)+edge])
        else:
            words=rng.choices(terms,k=rng.randint(0,135))
            q=rng.choice([""," ","-","。","\n"]).join(words)
        yield dict(op="select",query=q,tools=tools,limit=rng.randint(0,10),fill=n%11==0)


def compare(clis,requests):
    processes=[subprocess.Popen([cli],stdin=subprocess.PIPE,stdout=subprocess.PIPE) for cli in clis]
    try:
        for i,request in enumerate(requests,1):
            packet=(json.dumps(request,ensure_ascii=False)+"\n").encode()
            observations=[]
            for proc in processes:
                proc.stdin.write(packet)
                proc.stdin.flush()
                observations.append(proc.stdout.readline())
            if not observations[0] or len(set(observations))!=1:
                raise RuntimeError("Mismatch at record "+str(i))
    finally:
        for proc in processes:proc.stdin.close()
        for proc in processes:
            if proc.wait()!=0:raise RuntimeError("CLI failed")
    return i


if __name__=="__main__":
    args=argparse.ArgumentParser()
    for label in ["legacy","linear","indexed"]:
        args.add_argument(label,type=Path)
    a=args.parse_args()
    tools=catalog(a.indexed.resolve())
    classic=compare([a.legacy.resolve(),a.indexed.resolve()],generate(tools))
    index=compare([a.linear.resolve(),a.indexed.resolve()],
                  ({**x,"builtin_intents":True}for x in generate(tools)))
    print("Byte-identical results for",classic,"legacy requests and",index,"indexed requests")
