"""Numeric signals only. The queue is bounded and carries its causal path across delays."""
from collections import deque
import heapq
import math
import operator
from world import resolve,number,xyz,check_object,locked
from blend import is_locked

EVENTS=dict(button='按钮',switch='开关',slider='滑块',enter='进入区域',exit='离开区域',contact='接触',
            timer='定时器',time='时间轴',signal='信号')
ACTIONS=dict(toggle='翻转开关',set='设置属性',add='增量',map='滑块映射',variable='写变量',increase='变量累加',
             emit='发信号',play='播放',pause='暂停',seek='跳转')
COMPARE={'==':operator.eq,'!=':operator.ne,'>':operator.gt,'<':operator.lt,'>=':operator.ge,'<=':operator.le}


def checked(target,k,value):
    from studio_model import bounded
    from tracks import DISCRETE
    if k in DISCRETE:value=round(value)
    if k in ('visible','enabled','carVisible','chairVisible','cove','collision','dynamic') and value not in (0,1):
        raise ValueError('开关需要 0 或 1')
    if target.startswith('o'):check_object(k,value)
    else:bounded(k,value)
    return value


def validate(w,s):
    if not all(isinstance(k,str) and number(v) for k,v in w['variables'].items()):raise ValueError('无效变量')
    names=set()
    for rule in w['rules']:
        event=rule['event']
        name=rule['name']
        if not isinstance(name,str) or not name or name in names or event not in EVENTS:raise ValueError('规则名重复或类型无效')
        names.add(name)
        if event in ('timer','time','enter','exit'):
            value=rule['threshold']
            if not number(value) or value<(.025 if event=='timer' else 0):raise ValueError('时间或半径无效')
        if event in ('enter','exit','contact'):
            if any(rule[k] not in w['nodes'] for k in ('source','target')):raise ValueError('触发对象不存在')
        if rule.get('when'):
            k,op,n=rule['when']
            if k not in w['variables'] or op not in COMPARE or not number(n):raise ValueError('无效触发条件')
        if not rule['actions']:raise ValueError('请为规则添加动作')
        for a in rule['actions']:
            op=a['op']
            if op not in ACTIONS or not number(a.get('delay',0)) or a.get('delay',0)<0:raise ValueError('动作或延时无效')
            if not all(number(a.get(k,0)) for k in ('value','end')):raise ValueError('无效数值')
            if op in ('set','add','map','toggle'):
                n,k=a['target'],a['field']
                if n not in s or k not in s[n]:raise ValueError('动作对象或通道不存在')
                if op not in ('add','toggle'):checked(n,k,a['value'])
                if op=='map':checked(n,k,a['end'])
            if op in ('variable','increase','emit') and (not isinstance(a['field'],str) or not a['field']):
                raise ValueError('变量或信号缺少名称')


def install(doc,rule):
    w=doc.world
    validate(dict(w,rules=w['rules']+[rule]),doc.state)
    doc.checkpoint()
    w['rules'].append(rule)


class Logic:
    def __init__(self,doc,transport=None):
        self.doc=doc
        self.world=doc.world
        self.transport=transport
        self.clock=0.
        self.previous=-1.
        self.edges={}
        self.next={}
        self.trace=deque(maxlen=60)
        self.pending=[]
        self.serial=0
        self.values={r['name']:r.get('initial',0) for r in self.world['rules']}
        self.blocked=0

    def signal(self,name,value=1.,path=()):
        if not number(value):raise ValueError('无效输入')
        if name in path or len(path)>=24 or len(self.pending)>=128:
            self.blocked+=1
            self.trace.append('阻止重复触发  '+name)
            return
        rule=next((r for r in self.world['rules'] if r['name']==name),None)
        if not rule:return
        self.values[name]=value
        if rule.get('when'):
            key,op,target=rule['when']
            if not COMPARE[op](self.world['variables'][key],target):return
        self.trace.append(f'{self.clock:.2f}   {name}   {value:.3g}')
        t=self.clock
        for action in rule['actions']:
            if len(self.pending)>=128:
                self.blocked+=1
                break
            self.serial+=1
            t+=action.get('delay',0.)
            heapq.heappush(self.pending,(t,self.serial,action,value,path+(name,)))

    def execute(self,a,value,path):
        op=a['op']
        field=a.get('field','')
        val=a.get('value',1)
        if op=='emit':self.signal(field,val,path)
        elif op in ('variable','increase'):
            variables=self.world['variables']
            if op=='increase':val+=variables.get(field,0)
            if not number(val):raise ValueError('变量越界')
            variables[field]=val
        elif op in ('set','add','map','toggle'):
            n=a['target']
            if locked(self.doc.nodes,n) or is_locked(self.world,n,field):return
            p=self.doc.state[n]
            if op=='toggle':val=int(not p[field])
            if op=='add':val+=p[field]
            if op=='map':val+=(a['end']-val)*max(0,min(1,value))
            p[field]=checked(n,field,val)
        elif self.transport:self.transport(op,val)

    def step(self,dt,t,contacts=()):
        self.clock+=max(0.,dt)
        if self.previous>t:self.previous=-1.
        scene=None
        for rule in self.world['rules']:
            name,event=rule['name'],rule['event']
            trigger=False
            if event=='timer':
                delay=rule['threshold']
                deadline=self.next.get(name,delay)
                if self.clock>=deadline:
                    self.next[name]=deadline+delay*(1+int((self.clock-deadline)/delay))
                    trigger=True
            elif event=='time':trigger=self.previous<rule['threshold']<=t
            elif event in ('enter','exit','contact'):
                x,y=rule['source'],rule['target']
                if scene is None:scene=resolve(self.doc.state)
                active=(frozenset((x,y)) in contacts if event=='contact' else
                        math.dist(xyz(scene[x]),xyz(scene[y]))<=rule['threshold'])
                active=bool(active and scene[x]['visible'] and scene[y]['visible'])
                prev=self.edges.get(name,False)
                self.edges[name]=active
                trigger=(prev and not active) if event=='exit' else (active and not prev)
            if trigger:self.signal(name)
        self.previous=t
        changed=False
        for _ in range(128):
            if not self.pending or self.pending[0][0]>self.clock+1e-8:break
            _,_,action,value,path=heapq.heappop(self.pending)
            try:
                self.execute(action,value,path)
                changed=True
            except (ValueError,KeyError,OverflowError) as e:self.trace.append('跳过无效操作  '+str(e))
        return changed
