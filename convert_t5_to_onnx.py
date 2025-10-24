"""
Convert T5 NLP2SQL model to ONNX format for C++ integration
"""
import torch
from transformers import T5ForConditionalGeneration, T5Tokenizer
import os

def convert_t5_to_onnx(model_path, output_path="t5_sql_model.onnx"):
    """
    Convert T5 model to ONNX format for C++ integration
    
    Args:
        model_path: Path to your saved T5 model directory
        output_path: Output ONNX file path
    """
    print("🔄 Converting T5 model to ONNX format...")
    
    # Load the model and tokenizer
    print("📦 Loading model from:", model_path)
    model = T5ForConditionalGeneration.from_pretrained(model_path)
    tokenizer = T5Tokenizer.from_pretrained(model_path)
    
    model.eval()
    
    # Export tokenizer config for C++ usage
    vocab_file = os.path.join(model_path, "spiece.model")
    if not os.path.exists(vocab_file):
        print("⚠️  Warning: Could not find tokenizer file. Tokenizer will need manual setup.")
    else:
        print(f"✅ Tokenizer file found: {vocab_file}")
    
    # Create dummy input for T5 model
    # T5 expects input_ids and attention_mask
    batch_size = 1
    seq_length = 128  # Adjust based on your training
    
    dummy_inputs = {
        'input_ids': torch.randint(0, tokenizer.vocab_size, (batch_size, seq_length), dtype=torch.long),
        'attention_mask': torch.ones((batch_size, seq_length), dtype=torch.long)
    }
    
    print(f"📊 Model configuration:")
    print(f"   - Vocab size: {tokenizer.vocab_size}")
    print(f"   - Max sequence length: {seq_length}")
    print(f"   - Model parameters: {sum(p.numel() for p in model.parameters()):,}")
    
    # Export to ONNX
    print("🔧 Exporting to ONNX...")
    try:
        torch.onnx.export(
            model,
            (dummy_inputs['input_ids'], dummy_inputs['attention_mask']),
            output_path,
            export_params=True,
            opset_version=13,  # Use opset 13 for better transformer support
            do_constant_folding=True,
            input_names=['input_ids', 'attention_mask'],
            output_names=['logits'],
            dynamic_axes={
                'input_ids': {0: 'batch_size', 1: 'sequence_length'},
                'attention_mask': {0: 'batch_size', 1: 'sequence_length'},
                'logits': {0: 'batch_size', 1: 'sequence_length'}
            },
            verbose=False
        )
        
        print(f"✅ Model successfully converted to ONNX!")
        print(f"📁 Output file: {output_path}")
        
        # Save tokenizer info
        tokenizer_info = {
            'vocab_size': tokenizer.vocab_size,
            'model_max_length': tokenizer.model_max_length,
            'pad_token_id': tokenizer.pad_token_id,
            'eos_token_id': tokenizer.eos_token_id,
            'bos_token_id': tokenizer.bos_token_id,
            'unk_token_id': tokenizer.unk_token_id,
        }
        
        import json
        with open(output_path.replace('.onnx', '_tokenizer.json'), 'w') as f:
            json.dump(tokenizer_info, f, indent=2)
        
        print(f"📄 Tokenizer info saved to: {output_path.replace('.onnx', '_tokenizer.json')}")
        
        # File size
        size_mb = os.path.getsize(output_path) / (1024 * 1024)
        print(f"📊 ONNX model size: {size_mb:.2f} MB")
        
        return output_path
        
    except Exception as e:
        print(f"❌ Error converting to ONNX: {e}")
        print("\n💡 Alternative: You can use the PyTorch model directly with libtorch")
        return None

if __name__ == "__main__":
    # Configuration
    model_path = "./t5_sql_final_model"  # Path to your saved model
    output_path = "./t5_sql_model.onnx"
    
    if not os.path.exists(model_path):
        print(f"❌ Error: Model path not found: {model_path}")
        print("Please update the model_path variable to point to your model directory")
        exit(1)
    
    convert_t5_to_onnx(model_path, output_path)
    
    print("\n🎉 CONVERSION COMPLETE!")
    print("\n📋 Next steps:")
    print("1. Copy the ONNX model to your C++ project directory")
    print("2. Update LocalModelClient to use T5 tokenizer")
    print("3. Set MODEL_PATH environment variable")
    print("4. Build and test your C++ application")
