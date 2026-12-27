"""Foundry F07 local desktop panel. Launch explicitly; worker actions require separate confirmation."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import importlib
import json
import time

import FoundryOperator as Operator
import FoundryPanelModel as Model

REFRESH_MS = 4000
STALE_SECONDS = 12

def main(argv=None):
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--launch", action="store_true", help="explicitly open local desktop panel")
    a = cli.parse_args(argv)
    if not a.launch:
        cli.print_help()
        return 0
    # Lazy import means source tests and ordinary imports cannot open a window.
    import tkinter as tk
    from tkinter import ttk, messagebox
    state = importlib.import_module("FoundrySchedulerState")
    root = tk.Tk()
    Panel(root, tk, ttk, messagebox, state)
    root.mainloop()
    return 0

class Panel:
    def __init__(self, root, tk, ttk, messages, backend):
        self.root, self.tk, self.ttk, self.messages = root, tk, ttk, messages
        self.backend = backend
        self.snapshot = None
        self.stale = True
        self.closed = False
        self.future = None
        self.future_kind = None
        self.executor = ThreadPoolExecutor(max_workers=1, thread_name_prefix="foundry-panel")
        self.selected = None
        self.row_keys = {}
        self.buttons = {}
        self.feedback = tk.StringVar(value="Connecting to the existing local queue…")
        self.header = tk.StringVar(value="No confirmed snapshot yet")
        self.updated = tk.StringVar(value="Waiting for first read-only observation")
        self.filter = tk.StringVar()
        self.kind = tk.StringVar(value="All records")
        self.priority = tk.StringVar(value="+1")
        self.resume = tk.StringVar(value="auto")
        self.hint = tk.StringVar(value="Select an item to inspect available actions.")
        self.make_layout()
        root.protocol("WM_DELETE_WINDOW", self.close)
        root.after(100, self.refresh)
        root.after(150, self.tick)

    def make_layout(self):
        root, tk, ttk = self.root, self.tk, self.ttk
        root.title("Foundry | Development control")
        root.geometry("1240x800")
        root.minsize(900,600)
        root.configure(bg="#172329")
        style = ttk.Style(root)
        if "clam" in style.theme_names():
            style.theme_use("clam")
        style.configure(".", background="#172329", foreground="#eef2ed", font=("Segoe UI",10))
        style.configure("TFrame", background="#172329")
        style.configure("TLabel", background="#172329", foreground="#eef2ed")
        style.configure("Title.TLabel", font=("Segoe UI Semibold",22), foreground="#f0ca86")
        style.configure("Muted.TLabel", foreground="#aec0c1")
        style.configure("TButton", padding=(8,5), background="#2c414a", foreground="#f5f6ef")
        style.map("TButton", background=[("active","#42606b"),("disabled","#24333a")],
                  foreground=[("disabled","#8a999a")])
        style.configure("TCombobox", fieldbackground="#25383f", foreground="#eef2ed")
        style.configure("Treeview", background="#203138", fieldbackground="#203138", foreground="#edf0e7", rowheight=27)
        style.configure("Treeview.Heading", background="#334b55", foreground="#f3e8cd", font=("Segoe UI Semibold",10))
        style.map("Treeview", background=[("selected","#55747c")], foreground=[("selected","#ffffff")])
        host = ttk.Frame(root,padding=14);host.pack(fill="both",expand=True)
        top = ttk.Frame(host);top.pack(fill="x")
        ttk.Label(top,text="FOUNDRY",style="Title.TLabel").pack(side="left")
        ttk.Label(top,text="Local development control  ·  no native launch authority",style="Muted.TLabel").pack(side="left",padx=14)
        ttk.Button(top,text="Refresh",command=self.refresh).pack(side="right")
        ttk.Label(host,textvariable=self.header,justify="left",wraplength=1200).pack(anchor="w",pady=(8,3))
        ttk.Label(host,textvariable=self.updated,style="Muted.TLabel").pack(anchor="w")
        toolbar=ttk.Frame(host);toolbar.pack(fill="x",pady=(10,4))
        for name,label in (("auto","Auto"),("manual","Manual"),("pause","Pause"),("drain","Drain")):
            self.button(toolbar,name,label)
        ttk.Label(toolbar,text="Resume as").pack(side="left",padx=(9,3))
        combo=ttk.Combobox(toolbar,textvariable=self.resume,values=("auto","manual"),state="readonly",width=8)
        combo.pack(side="left");combo.bind("<<ComboboxSelected>>",lambda _e:self.update_actions())
        self.button(toolbar,"resume","Resume")
        self.button(toolbar,"run-next","Run next")
        self.button(toolbar,"gaming-on","Gaming mode")
        self.button(toolbar,"gaming-off","Full development")
        lifecycle=ttk.Frame(host);lifecycle.pack(fill="x",pady=(0,6))
        for name,label in (("start","Start worker"),("stop","Request stop"),("restart","Restart (safe stop)"),("settings","Policy settings")):
            self.button(lifecycle,name,label)
        self.lifecycle_hint=tk.StringVar(value="Waiting for actual lifecycle status")
        ttk.Label(lifecycle,textvariable=self.lifecycle_hint,style="Muted.TLabel",wraplength=800).pack(side="left",padx=7)
        self.progress=ttk.Progressbar(host,mode="indeterminate",length=100)
        self.progress.pack(fill="x",pady=(0,6))
        notebook=ttk.Notebook(host);notebook.pack(fill="both",expand=True)
        queue_tab=ttk.Frame(notebook,padding=8);machine_tab=ttk.Frame(notebook,padding=8)
        notebook.add(queue_tab,text="Queue · contributions · evidence");notebook.add(machine_tab,text="Running / machine / registry")
        tools=ttk.Frame(queue_tab);tools.pack(fill="x",pady=(0,7))
        ttk.Label(tools,text="Find project / ID / state").pack(side="left")
        search=ttk.Entry(tools,textvariable=self.filter,width=30);search.pack(side="left",padx=7)
        kinds=ttk.Combobox(tools,textvariable=self.kind,values=("All records","grant","pending","claim","routine","standing-policy","standing-review"),state="readonly",width=17)
        kinds.pack(side="left")
        self.filter.trace_add("write",lambda *_:self.draw_rows());kinds.bind("<<ComboboxSelected>>",lambda _e:self.draw_rows())
        ttk.Button(tools,text="Copy selected ID",command=self.copy_id).pack(side="right")
        pane=ttk.Panedwindow(queue_tab,orient="horizontal");pane.pack(fill="both",expand=True)
        table_frame=ttk.Frame(pane);details_frame=ttk.Frame(pane)
        pane.add(table_frame,weight=3);pane.add(details_frame,weight=2)
        cols=("kind","project","state","priority","age","id")
        self.table=ttk.Treeview(table_frame,columns=cols,show="headings",selectmode="browse")
        for key,title,width in zip(cols,("Kind","Project / routine","State","Priority","Age","Exact ID"),(100,150,145,62,72,195)):
            self.table.heading(key,text=title);self.table.column(key,width=width,minwidth=55,anchor="w")
        vs=ttk.Scrollbar(table_frame,orient="vertical",command=self.table.yview)
        hs=ttk.Scrollbar(table_frame,orient="horizontal",command=self.table.xview)
        self.table.configure(yscrollcommand=vs.set,xscrollcommand=hs.set)
        self.table.grid(row=0,column=0,sticky="nsew");vs.grid(row=0,column=1,sticky="ns");hs.grid(row=1,column=0,sticky="ew")
        table_frame.rowconfigure(0,weight=1);table_frame.columnconfigure(0,weight=1)
        self.table.bind("<<TreeviewSelect>>",self.select)
        ttk.Label(details_frame,text="Exact selected record · read only",style="Muted.TLabel").pack(anchor="w",pady=(0,5))
        self.detail=self.text_area(details_frame)
        self.machine=self.text_area(machine_tab)
        actions=ttk.Frame(queue_tab);actions.pack(fill="x",pady=(7,3))
        for name,label in (("run-now","Run now"),("hold","Hold"),("release","Release"),("cancel","Cancel pending"),("retry","Retry"),("skip","Skip optional")):
            self.button(actions,name,label)
        ttk.Label(actions,text="Priority").pack(side="left",padx=(7,3))
        priority=ttk.Combobox(actions,textvariable=self.priority,values=("+1","+2","-1","-2"),state="readonly",width=5)
        priority.pack(side="left");priority.bind("<<ComboboxSelected>>",lambda _e:self.update_actions())
        self.button(actions,"prioritize","Prioritize")
        self.button(actions,"deprioritize","Deprioritize")
        ttk.Label(queue_tab,textvariable=self.hint,style="Muted.TLabel",wraplength=1160).pack(anchor="w")
        ttk.Label(host,textvariable=self.feedback,justify="left",wraplength=1200).pack(anchor="w",pady=(9,0))
        self.set_text(self.detail,"Waiting for actual scheduler status.")
        self.set_text(self.machine,"Waiting for read-only machine and registry snapshot.")
        self.update_actions()

    def text_area(self,parent):
        tk,ttk=self.tk,self.ttk
        box=ttk.Frame(parent);box.pack(fill="both",expand=True)
        text=tk.Text(box,wrap="word",height=10,width=40,bg="#203138",fg="#edf0e7",
                     selectbackground="#55747c",insertbackground="#edf0e7",font=("Consolas",10),relief="flat",padx=9,pady=8)
        sc=ttk.Scrollbar(box,orient="vertical",command=text.yview)
        text.configure(yscrollcommand=sc.set,state="disabled")
        text.pack(side="left",fill="both",expand=True);sc.pack(side="right",fill="y")
        return text

    def set_text(self,widget,value):
        widget.configure(state="normal");widget.delete("1.0","end");widget.insert("1.0",value);widget.configure(state="disabled")

    def button(self,parent,name,label):
        b=self.ttk.Button(parent,text=label,command=lambda:self.command(name))
        b.pack(side="left",padx=(0,4));self.buttons[name]=b

    def refresh(self):
        if self.closed or self.future is not None:
            return
        self.future_kind="refresh"
        self.future=self.executor.submit(Model.read_snapshot,Operator.ROOT,self.backend)
        self.update_actions()

    def tick(self):
        if self.closed:return
        if self.future is not None and self.future.done():
            task,kind=self.future,self.future_kind
            self.future=None;self.future_kind=None
            try:
                result=task.result()
                if kind=="refresh":
                    self.snapshot=result;self.stale=False
                    self.header.set(Model.summary(result))
                    self.updated.set("Last confirmed read: "+time.strftime("%H:%M:%S",time.localtime(result.observed_at)))
                    self.draw_rows();self.draw_machine()
                else:
                    # Direct durable response, not a prediction or success claim about running.
                    # Existing non-lifecycle response: saved request/state only; no native launch.
                    self.feedback.set(Model.response_message(result))
                    self.stale=True;self.refresh()
            except (ValueError,OSError,KeyError,TypeError,RuntimeError) as exc:
                self.stale=True
                self.feedback.set(f"{'Control refused' if kind=='command' else 'Read unavailable'}: {exc}")
                self.updated.set("STALE · last known snapshot retained; controls disabled")
                if kind=="command":self.refresh()
            except Exception as exc:
                self.stale=True;self.feedback.set("Local observation failed: "+type(exc).__name__+": "+str(exc))
                self.updated.set("STALE · refresh required; controls disabled")
            self.update_actions()
        if self.snapshot and time.time()-self.snapshot.observed_at>STALE_SECONDS:
            self.stale=True
            self.updated.set("STALE · last known snapshot retained; controls disabled")
            self.update_actions()
        if self.future is None and (not self.snapshot or time.time()-self.snapshot.observed_at>=REFRESH_MS/1000):
            # Limit polling on a disconnected host as well.
            if not hasattr(self,"next_poll") or time.monotonic()>=self.next_poll:
                self.next_poll=time.monotonic()+REFRESH_MS/1000;self.refresh()
        self.root.after(150,self.tick)

    @staticmethod
    def compact(actual):
        text=json.dumps(actual,ensure_ascii=False)
        return text[:400]+("…" if len(text)>400 else "")

    def current_action(self,name):
        if not self.snapshot or self.stale or self.future is not None:
            return Model.Action(False,"Wait for a fresh confirmed scheduler snapshot")
        try:level=int(self.priority.get())
        except ValueError:level=None
        return Model.action(self.snapshot,name,self.selected,level=level,resume=self.resume.get())

    def update_actions(self):
        reasons=[]
        for name,button in self.buttons.items():
            plan=self.current_action(name)
            button.configure(state="normal" if plan.enabled else "disabled")
            if not plan.enabled and name in ("run-now","cancel","retry","skip"):
                reasons.append(name+": "+plan.reason)
        self.lifecycle_hint.set(Model.lifecycle_summary(self.snapshot) if self.snapshot and not self.stale else "Lifecycle status unavailable or stale; refresh required")
        self.hint.set("  ·  ".join(reasons) or "Controls use the selected record's exact observed revision/attempt; worker admission still applies.")

    def command(self,name):
        plan=self.current_action(name)
        if not plan.enabled:
            self.feedback.set("Not available: "+plan.reason);return
        if plan.confirm and not self.messages.askyesno("Review consequential control",plan.confirm,parent=self.root):
            return
        # The modal may have allowed a refresh/selection change. Never apply a
        # different plan merely because it has the same button label.
        current=self.current_action(name)
        if current!=plan:
            self.feedback.set("Selection or scheduler snapshot changed; review again")
            self.refresh();return
        self.feedback.set("Submitting exact typed operator request; awaiting actual backend response…")
        self.future_kind="command"
        self.future=self.executor.submit(Model.execute,plan,self.backend)
        self.update_actions()

    def draw_rows(self):
        if not self.snapshot:return
        selected=self.selected
        q=self.filter.get().casefold().strip();kind=self.kind.get()
        existing=self.table.get_children()
        if existing:self.table.delete(*existing)
        self.row_keys={}
        keep=None
        for r in Model.rows(self.snapshot):
            values=(r.key[0],r.project,r.state,r.priority,r.age,r.key[1])
            if kind!="All records" and r.key[0]!=kind:continue
            if q and q not in (" ".join(values)+" "+r.reason).casefold():continue
            iid=self.table.insert("","end",values=values)
            self.row_keys[iid]=r.key
            if r.key==selected:keep=iid
        if keep:
            self.table.selection_set(keep);self.table.focus(keep)
        else:self.selected=None
        self.set_text(self.detail,Model.detail(self.snapshot,self.selected))
        self.update_actions()

    def select(self,_event=None):
        sel=self.table.selection();self.selected=self.row_keys.get(sel[0]) if sel else None
        if self.snapshot:self.set_text(self.detail,Model.detail(self.snapshot,self.selected))
        self.update_actions()

    def copy_id(self):
        if self.selected:
            self.root.clipboard_clear();self.root.clipboard_append(self.selected[1])
            self.feedback.set("Selected exact ID copied.")

    def draw_machine(self):
        s=self.snapshot
        running=any(x.get("state")=="running" for x in s.raw.get("claims",{}).values())
        if running and not getattr(self,"progress_running",False):self.progress.start(100);self.progress_running=True
        elif not running and getattr(self,"progress_running",False):self.progress.stop();self.progress_running=False
        readable={k.removesuffix("_bytes")+"_GiB":round(v/2**30,2) if isinstance(v,(int,float)) else "unavailable" for k,v in s.machine.items() if k.endswith("bytes")}
        payload={"machine_readable":readable,"machine_observation":s.machine,"explicit_gaming":s.gaming,
                 "recorded_worker":s.raw.get("worker"),"lifecycle":s.raw.get("lifecycle"),"control":s.raw.get("control"),
                 "evaluation":s.raw.get("evaluation"),"routine_registry":s.raw.get("routines"),
                 "standing_policies":s.raw.get("auto_policies"),"warnings":s.warnings,
                 "ETA":"Unavailable; current API has no reviewed basis",
                 "publication_authority":False}
        self.set_text(self.machine,json.dumps(payload,indent=2,ensure_ascii=False))

    def close(self):
        # Closing the dashboard is not a Stop/Cancel command. Finish any already
        # submitted short durable operator call; never terminate a native process.
        self.closed=True
        self.executor.shutdown(wait=False,cancel_futures=True)
        self.root.destroy()

if __name__=="__main__":
    raise SystemExit(main())
