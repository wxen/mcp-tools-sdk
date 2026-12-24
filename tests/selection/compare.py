#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Offline paired tool inventory test. No media, model or network operation."""
import argparse, json, subprocess as sp
from pathlib import Path

WORDS={'image':'image_generate','video':'video_generate','search':'web_search','read':'page_read'}
ALIASES={v:k for k,v in WORDS.items()}


def check(condition,label):
    if not condition:
        raise ValueError(label)


class Client:
    def __init__(self,exe):
        self.p=sp.Popen([exe.resolve()],stdin=sp.PIPE,stdout=sp.PIPE,text=True,encoding="utf-8")
    def ask(self,request):
        self.p.stdin.write(json.dumps(request,ensure_ascii=False)+'\n')
        self.p.stdin.flush()
        response=json.loads(self.p.stdout.readline())
        check(response['ok'],"request failed")
        return response
    def close(self):
        self.p.stdin.close()
        check(self.p.wait()==0,"client exit")


def compare(old,new,design):
    questions=json.loads((design/'cases.json').read_bytes())['cases']
    keys={x['id']:x for x in json.loads((design/'key.json').read_bytes())['cases']}
    a,b=Client(old),Client(new)
    full=a.ask({'op':'catalog'})['tools']
    check(b.ask({'op':'catalog'})['tools']==full,'catalog')
    defs=[v for v in full if v['name'] in ALIASES]
    check(len(defs)==4,'inventory')
    results=[]
    for c in questions:
        uid=c['id']
        q={'op':'select','tools':defs,'query':c['question'],'limit':10}
        legacy=a.ask(q)
        check(b.ask(q)==legacy,'default behavior')
        proposed=b.ask({**q,'builtin_intents':True})
        expected=sorted(keys[uid]['expected'])
        check(len(set(expected))==len(expected) and set(expected)<=WORDS.keys(),'key domain')
        r={'id':uid,'language':c['language'],'expected':expected}
        for name,response in [('legacy',legacy),('candidate',proposed)]:
            offered=sorted(ALIASES[t['name']] for t in response['tools'])
            r[name]=dict(offered=offered,exact=offered==expected,missed=sorted(set(expected)-set(offered)),
                         extra=sorted(set(offered)-set(expected)))
        results.append(r)
    a.close()
    b.close()
    check(len(questions)==len(results)==len(keys),'row count')
    return results


def summarize(results):
    def stats(arm):
        counts={}
        for name,group in [('all',results),*[(lang,[v for v in results if v['language']==lang])for lang in ('en','zh','ja')],
                          ('text',[v for v in results if not v['expected']]),
                          ('paired',[v for v in results if v['expected']==['image','video']])]:
            counts[name]=dict(n=len(group),exact=sum(t[arm]['exact']for t in group),
                              missed=sum(len(t[arm]['missed']) for t in group),
                              extra=sum(len(t[arm]['extra']) for t in group))
        counts['tools']={k:dict(expected=sum(k in r['expected']for r in results),
                        missed=sum(k in r[arm]['missed']for r in results),
                        extra=sum(k in r[arm]['extra']for r in results))for k in WORDS}
        return counts
    out={k:stats(k)for k in ('legacy','candidate')}
    for k in ('candidate','legacy'):
        other='legacy' if k=='candidate'else 'candidate'
        out[k]['gains']=[r['id']for r in results if r[k]['exact']and not r[other]['exact']]
    a,b=out['legacy'],out['candidate']
    out['pass']=b['all']['exact']>a['all']['exact']and b['text']['extra']<=a['text']['extra'] and all(
        b[k]['exact']>=a[k]['exact']for k in ('en','zh','ja','paired'))
    return out


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    for name in ('old','new','design','output'):
        parser.add_argument(name,type=Path)
    args=parser.parse_args()
    results=compare(args.old,args.new,args.design)
    totals=summarize(results)
    with args.output.open('x',encoding='utf-8')as f:
        json.dump(dict(totals=totals,cases=results),f,ensure_ascii=False,indent=2)
        f.write('\n')
    for name in ('legacy','candidate'):
        print(name, {k:v for k,v in totals[name].items()if k not in ('gains','tools')})
    print('Screen passed',totals['pass'])
