"""LoRA fine-tuning on a free Google Colab GPU:  pip install transformers peft datasets accelerate"""
from datasets import load_dataset
from transformers import AutoModelForCausalLM, AutoTokenizer, Trainer, TrainingArguments, DataCollatorForLanguageModeling
from peft import LoraConfig, get_peft_model
name="Qwen/Qwen2.5-Coder-0.5B-Instruct"
tok=AutoTokenizer.from_pretrained(name)
model=get_peft_model(AutoModelForCausalLM.from_pretrained(name),LoraConfig(r=8,lora_alpha=16,target_modules=["q_proj","v_proj"],task_type="CAUSAL_LM"))
data=load_dataset("json",data_files="data.jsonl")["train"].map(lambda r:tok(r["prompt"]+r["code"]+tok.eos_token,truncation=True,max_length=256),remove_columns=["prompt","code"]).train_test_split(test_size=0.1)
Trainer(model=model,args=TrainingArguments("out",num_train_epochs=3,per_device_train_batch_size=8,learning_rate=2e-4,logging_steps=20,report_to="none"),
        train_dataset=data["train"],data_collator=DataCollatorForLanguageModeling(tok,mlm=False)).train()
model.save_pretrained("langstudio-lora")
q="Language: Nova\nRequest: sum of 1 to 7\nCode:\n"
print(tok.decode(model.generate(**tok(q,return_tensors="pt").to(model.device),max_new_tokens=100)[0]))
