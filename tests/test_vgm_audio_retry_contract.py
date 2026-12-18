from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'src/main.cpp').read_text()
start=s.index('void audioTask(void*)')
end=s.index('String cropUtf8(',start)
a=s[start:end]
assert 'bool pendingSpeakerBlock = false;' in a
assert 'if (!pendingSpeakerBlock)' in a
assert 'gEngine->render(buffer[blk], kAudioBlock);' in a
assert 'pendingSpeakerBlock = true;' in a
assert 'if (!M5.Speaker.playRaw(' in a
fail=a.index('if (!M5.Speaker.playRaw(')
assert 'pendingSpeakerBlock = false;' in a[fail:]
assert a.index('pendingSpeakerBlock = false;',fail) > a.index('continue;',fail)
assert a.index('blk = (blk + 1) % 3;',fail) > a.index('pendingSpeakerBlock = false;',fail)
assert 'if(gPaused.load(std::memory_order_acquire)){\n      pendingSpeakerBlock=false;' in a
print('PASS: speaker rejects are retried without dropping PCM blocks or moving the record twice')
