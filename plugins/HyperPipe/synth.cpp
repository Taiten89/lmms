#include "HyperPipe.h"

#include <limits>

namespace {
	const float inf = std::numeric_limits<float>::infinity();
}

namespace lmms::hyperpipe
{

void HPNode::resetState() {}

HPOsc::HPOsc(HPModel* model, int model_i, shared_ptr<HPOscModel> nmodel) :
		m_nmodel(nmodel),
		m_arguments(model->instantiateArguments(model_i))
{}

float HPOsc::processFrame(Params p) {
	float ph = 0;
	if (m_arguments.empty()) {
		// synthesize shape as is
		ph = p.ph;
	}
	else {
		// mix audio of all "arguments"
		for (auto &argument : m_arguments) {
			ph += argument->processFrame(p);
		}
		// amp the audio signal, if multiple "arguments"
		ph /= m_arguments.size();
		// translate the audio signal into the "phase" range (0...1)
		ph = (ph + 1) / 2;
	}
	ph += m_nmodel->m_ph.value() / 360.0f;
	ph = hpposmodf(ph);
	return shape(ph);
}

void HPOsc::resetState() {
	HPNode::resetState();
	for (auto &argument : m_arguments) {
		argument->resetState();
	}
}

HPSynth::HPSynth(HPInstrument* instrument, NotePlayHandle* nph, HPModel* model) :
		m_instrument(instrument),
		m_nph(nph)
{
	auto &nodes = model->m_nodes;
	if (nodes.size() > 0) {
		m_lastNode = nodes.back()->instantiate(model, nodes.size() - 1);
	}
}

array<float,2> HPSynth::processFrame(float freq, float srate) {
	float f = m_lastNode->processFrame(HPNode::Params {
		freq: freq,
		freqMod: freq,
		srate: srate,
		ph: m_ph,
	});
	if (f > 100000)         f = 100000.0;
	else if (f < -100000)   f = -100000.0;
	else if (!isfinite(f))  f = 0.0;
	m_ph += freq / srate;
	m_ph = hpposmodf(m_ph);
	return {f, f};
}

} // namespace lmms::hyperpipe
