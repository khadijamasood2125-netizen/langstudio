"""Builds data.jsonl: requests paired with correct LANGSTUDIO programs in several keyword styles."""
import json, random
STYLES={"Standard":("int","print","if","else","while"),"Nova":("whole","show","check","otherwise","repeat"),"Urdu":("adad","dikhao","agar","warna","jabtak")}
ASK=["{}","{} ka code likho","write code: {}","mujhe {} chahiye"]
rows=[]
for name,(t,p,i,e,w) in STYLES.items():
    for n in range(2,41):
        tasks={f"sum of 1 to {n}":f"{t} s = 0\n{t} k = 1\n{w} k <= {n} {{\n    s = s + k\n    k = k + 1\n}}\n{p} s",
               f"factorial of {min(n,15)}":f"{t} r = 1\nfor k = 1 to {min(n,15)} {{\n    r = r * k\n}}\n{p} r",
               f"table of {n}":f"for k = 1 to 10 {{\n    {p} {n} * k\n}}",
               f"is {n} greater than 10":f"{i} {n} > 10 {{\n    {p} \"yes\"\n}} {e} {{\n    {p} \"no\"\n}}"}
        for task,code in tasks.items():
            rows.append({"prompt":f"Language: {name}\nRequest: {random.choice(ASK).format(task)}\nCode:\n","code":code})
random.shuffle(rows)
open("data.jsonl","w").write("\n".join(json.dumps(r) for r in rows))
print(len(rows),"examples")
