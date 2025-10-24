"""
T5 NLP2SQL Inference Server for C++ Integration
This server runs your T5 model locally and serves predictions via HTTP
"""
from flask import Flask, request, jsonify
from transformers import T5ForConditionalGeneration, T5Tokenizer
import torch
import os
import sys

app = Flask(__name__)

# Global model and tokenizer
model = None
tokenizer = None

def load_model(model_path):
    """Load the T5 model and tokenizer"""
    global model, tokenizer
    
    print(f"🔄 Loading model from: {model_path}")
    
    try:
        model = T5ForConditionalGeneration.from_pretrained(model_path)
        tokenizer = T5Tokenizer.from_pretrained(model_path)
        model.eval()
        
        print("✅ Model loaded successfully!")
        print(f"📊 Vocab size: {tokenizer.vocab_size}")
        
        # Move to GPU if available
        if torch.cuda.is_available():
            model = model.cuda()
            print("🚀 Using GPU acceleration")
        else:
            print("💻 Using CPU")
            
        return True
        
    except Exception as e:
        print(f"❌ Error loading model: {e}")
        return False

@app.route('/health', methods=['GET'])
def health_check():
    """Health check endpoint"""
    return jsonify({
        'status': 'healthy',
        'model_loaded': model is not None,
        'device': 'cuda' if torch.cuda.is_available() else 'cpu'
    })

@app.route('/predict', methods=['POST'])
def predict():
    """Generate SQL from natural language question"""
    try:
        data = request.get_json()
        
        if not data or 'prompt' not in data:
            return jsonify({'error': 'Missing prompt field'}), 400
        
        prompt = data['prompt']
        
        if not prompt:
            return jsonify({'error': 'Empty prompt'}), 400
        
        # Tokenize input
        inputs = tokenizer(
            prompt,
            return_tensors="pt",
            padding=True,
            truncation=True,
            max_length=128
        )
        
        # Move to GPU if available
        if torch.cuda.is_available():
            inputs = {k: v.cuda() for k, v in inputs.items()}
        
        # Generate SQL
        with torch.no_grad():
            outputs = model.generate(
                inputs['input_ids'],
                attention_mask=inputs['attention_mask'],
                max_length=128,
                num_beams=4,
                early_stopping=True,
                do_sample=False
            )
        
        # Decode output
        sql = tokenizer.decode(outputs[0], skip_special_tokens=True)
        
        return jsonify({
            'sql': sql,
            'prompt': prompt
        })
        
    except Exception as e:
        return jsonify({'error': str(e)}), 500

@app.route('/batch', methods=['POST'])
def batch_predict():
    """Generate SQL for multiple prompts"""
    try:
        data = request.get_json()
        
        if not data or 'prompts' not in data:
            return jsonify({'error': 'Missing prompts field'}), 400
        
        prompts = data['prompts']
        
        if not isinstance(prompts, list):
            return jsonify({'error': 'Prompts must be a list'}), 400
        
        results = []
        
        for prompt in prompts:
            inputs = tokenizer(
                prompt,
                return_tensors="pt",
                padding=True,
                truncation=True,
                max_length=128
            )
            
            if torch.cuda.is_available():
                inputs = {k: v.cuda() for k, v in inputs.items()}
            
            with torch.no_grad():
                outputs = model.generate(
                    inputs['input_ids'],
                    attention_mask=inputs['attention_mask'],
                    max_length=128,
                    num_beams=4,
                    early_stopping=True
                )
            
            sql = tokenizer.decode(outputs[0], skip_special_tokens=True)
            results.append({'prompt': prompt, 'sql': sql})
        
        return jsonify({'results': results})
        
    except Exception as e:
        return jsonify({'error': str(e)}), 500

if __name__ == '__main__':
    # Configuration
    model_path = "./t5_sql_final_model"
    
    # Allow override via command line
    if len(sys.argv) > 1:
        model_path = sys.argv[1]
    
    # Check if model exists
    if not os.path.exists(model_path):
        print(f"❌ Error: Model path not found: {model_path}")
        print("Usage: python t5_server.py [model_path]")
        sys.exit(1)
    
    # Load model
    if not load_model(model_path):
        print("❌ Failed to load model. Exiting.")
        sys.exit(1)
    
    # Start server
    print("\n🚀 Starting T5 Inference Server...")
    print("📡 Server running on http://127.0.0.1:5000")
    print("📝 Endpoints:")
    print("   - POST /predict - Single prediction")
    print("   - POST /batch - Batch predictions")
    print("   - GET /health - Health check")
    print("\n💡 Press Ctrl+C to stop\n")
    
    app.run(host='127.0.0.1', port=5000, threaded=False)
