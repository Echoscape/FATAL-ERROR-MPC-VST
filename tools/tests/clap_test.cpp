// fe_clap_test: a minimal CLAP host that checks the Fatal Error CLAP.   fe_clap_test "Fatal Error.clap"
#include <clap/clap.h>
#include <dlfcn.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int fails = 0;
#define CHECK(c, ...) do { if (c) { std::printf("PASS  "); } else { std::printf("FAIL  "); ++fails; } std::printf(__VA_ARGS__); std::printf("\n"); } while (0)

static int rescans = 0;
static void h_rescan(const clap_host_t*, clap_param_rescan_flags) { ++rescans; }
static void h_clear(const clap_host_t*, clap_id, clap_param_clear_flags) {}
static void h_req_flush(const clap_host_t*) {}
static const clap_host_params_t hostParams = { h_rescan, h_clear, h_req_flush };
static const void* h_ext(const clap_host_t*, const char* id) { return !std::strcmp(id, CLAP_EXT_PARAMS) ? &hostParams : nullptr; }
static void h_noop(const clap_host_t*) {}
static clap_host_t host = { CLAP_VERSION_INIT, nullptr, "clap_test", "ECHOSCAPE", "", "1.0", h_ext, h_noop, h_noop, h_noop };

// event lists
struct InEvents { std::vector<std::vector<uint8_t>> evs; clap_input_events_t list; };
static uint32_t in_size(const clap_input_events_t* l) { return (uint32_t)static_cast<InEvents*>(l->ctx)->evs.size(); }
static const clap_event_header_t* in_get(const clap_input_events_t* l, uint32_t i)
{ return reinterpret_cast<const clap_event_header_t*>(static_cast<InEvents*>(l->ctx)->evs[i].data()); }
struct OutEvents { int count = 0; std::vector<std::pair<clap_id, double>> values; clap_output_events_t list; };
static bool out_push(const clap_output_events_t* l, const clap_event_header_t* h)
{
    auto* o = static_cast<OutEvents*>(l->ctx);
    ++o->count;
    if (h->type == CLAP_EVENT_PARAM_VALUE) { auto* v = reinterpret_cast<const clap_event_param_value_t*>(h); o->values.push_back({ v->param_id, v->value }); }
    return true;
}
static void addParam(InEvents& in, clap_id id, double v, uint32_t time = 0)
{
    clap_event_param_value_t e {};
    e.header.size = sizeof e; e.header.time = time; e.header.space_id = CLAP_CORE_EVENT_SPACE_ID; e.header.type = CLAP_EVENT_PARAM_VALUE;
    e.param_id = id; e.note_id = -1; e.port_index = -1; e.channel = -1; e.key = -1; e.value = v;
    std::vector<uint8_t> b(sizeof e); std::memcpy(b.data(), &e, sizeof e); in.evs.push_back(b);
}

struct Buf { std::vector<uint8_t> d; size_t rd = 0; };
static int64_t os_write(const clap_ostream_t* s, const void* b, uint64_t n) { auto* B = static_cast<Buf*>(s->ctx); B->d.insert(B->d.end(), (const uint8_t*)b, (const uint8_t*)b + n); return (int64_t)n; }
static int64_t is_read(const clap_istream_t* s, void* b, uint64_t n)
{ auto* B = static_cast<Buf*>(s->ctx); size_t k = std::min<size_t>(n, B->d.size() - B->rd); std::memcpy(b, B->d.data() + B->rd, k); B->rd += k; return (int64_t)k; }

// preset-discovery indexer / receiver
static int locations = 0, presets = 0;
static std::vector<std::string> presetNames;
static bool ix_ft(const clap_preset_discovery_indexer_t*, const clap_preset_discovery_filetype_t*) { return true; }
static bool ix_loc(const clap_preset_discovery_indexer_t*, const clap_preset_discovery_location_t* l) { ++locations; return l->kind == CLAP_PRESET_DISCOVERY_LOCATION_PLUGIN && l->location == nullptr; }
static bool ix_sp(const clap_preset_discovery_indexer_t*, const clap_preset_discovery_soundpack_t*) { return true; }
static const void* ix_ext(const clap_preset_discovery_indexer_t*, const char*) { return nullptr; }
static void r_err(const clap_preset_discovery_metadata_receiver_t*, int32_t, const char*) {}
static bool r_begin(const clap_preset_discovery_metadata_receiver_t*, const char* name, const char*) { ++presets; presetNames.push_back(name); return true; }
static void r_pid(const clap_preset_discovery_metadata_receiver_t*, const clap_universal_plugin_id_t*) {}
static void r_str(const clap_preset_discovery_metadata_receiver_t*, const char*) {}
static void r_flags(const clap_preset_discovery_metadata_receiver_t*, uint32_t) {}
static void r_ts(const clap_preset_discovery_metadata_receiver_t*, clap_timestamp, clap_timestamp) {}
static void r_kv(const clap_preset_discovery_metadata_receiver_t*, const char*, const char*) {}

struct Run
{
    const clap_plugin_t* p; const clap_plugin_params_t* params;
    double sr; int64_t pos = 0;
    std::vector<float> L, R;
    // render n frames of input (in) with transport at 120 BPM playing
    void render(const std::vector<float>& inL, InEvents* ev = nullptr, OutEvents* outEv = nullptr)
    {
        const uint32_t B = 256;
        L.assign(inL.size(), 0); R.assign(inL.size(), 0);
        std::vector<float> iL(B), iR(B), oL(B), oR(B);
        InEvents empty; empty.list = { &empty, in_size, in_get };
        OutEvents dropOut; dropOut.list = { &dropOut, out_push };
        for (size_t i = 0; i < inL.size(); i += B)
        {
            uint32_t n = (uint32_t)std::min<size_t>(B, inL.size() - i);
            std::memcpy(iL.data(), &inL[i], n * 4); std::memcpy(iR.data(), &inL[i], n * 4);
            float* ip[2] = { iL.data(), iR.data() }; float* op[2] = { oL.data(), oR.data() };
            clap_audio_buffer_t ib {}; ib.data32 = ip; ib.channel_count = 2;
            clap_audio_buffer_t ob {}; ob.data32 = op; ob.channel_count = 2;
            clap_event_transport_t t {};
            t.header.size = sizeof t; t.header.type = CLAP_EVENT_TRANSPORT; t.header.space_id = CLAP_CORE_EVENT_SPACE_ID;
            t.flags = CLAP_TRANSPORT_HAS_TEMPO | CLAP_TRANSPORT_HAS_BEATS_TIMELINE | CLAP_TRANSPORT_IS_PLAYING | CLAP_TRANSPORT_HAS_TIME_SIGNATURE;
            t.tempo = 120.0; t.song_pos_beats = (clap_beattime)std::llround(pos / sr * 2.0 * CLAP_BEATTIME_FACTOR); t.tsig_num = 4; t.tsig_denom = 4;
            clap_process_t pr {};
            pr.steady_time = pos; pr.frames_count = n; pr.transport = &t;
            pr.audio_inputs = &ib; pr.audio_inputs_count = 1; pr.audio_outputs = &ob; pr.audio_outputs_count = 1;
            pr.in_events = (ev && i == 0) ? &ev->list : &empty.list;
            pr.out_events = outEv ? &outEv->list : &dropOut.list;
            p->process(p, &pr);
            std::memcpy(&L[i], oL.data(), n * 4); std::memcpy(&R[i], oR.data(), n * 4);
            pos += n;
        }
    }
};

int main(int argc, char** argv)
{
    void* h = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!h) { std::printf("FAIL  dlopen: %s\n", dlerror()); return 1; }
    auto* entry = (const clap_plugin_entry_t*)dlsym(h, "clap_entry");
    CHECK(entry && entry->init(argv[1]), "clap_entry found and init");
    auto* fac = (const clap_plugin_factory_t*)entry->get_factory(CLAP_PLUGIN_FACTORY_ID);
    CHECK(fac && fac->get_plugin_count(fac) == 1, "plugin factory with 1 plugin");
    const clap_plugin_descriptor_t* d = fac->get_plugin_descriptor(fac, 0);
    std::printf("INFO  %s / %s / %s / %s; features:", d->id, d->name, d->vendor, d->version);
    for (const char* const* f = d->features; *f; ++f) std::printf(" %s", *f);
    std::printf("\n");
    auto* pdf = (const clap_preset_discovery_factory_t*)entry->get_factory(CLAP_PRESET_DISCOVERY_FACTORY_ID);
    CHECK(pdf && pdf->count(pdf) == 1, "preset discovery factory");
    clap_preset_discovery_indexer_t ix { CLAP_VERSION_INIT, "clap_test", "", "", "", nullptr, ix_ft, ix_loc, ix_sp, ix_ext };
    auto* prov = pdf->create(pdf, &ix, pdf->get_descriptor(pdf, 0)->id);
    CHECK(prov && prov->init(prov) && locations == 1, "provider declares one in-plugin location");
    clap_preset_discovery_metadata_receiver_t rc { nullptr, r_err, r_begin, r_pid, r_str, r_flags, r_str, r_str, r_ts, r_str, r_kv };
    prov->get_metadata(prov, CLAP_PRESET_DISCOVERY_LOCATION_PLUGIN, nullptr, &rc);
    CHECK(presets == 32, "preset discovery lists %d presets (first '%s', last '%s')", presets, presetNames.front().c_str(), presetNames.back().c_str());
    prov->destroy(prov);
    const char* names[16];
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        const clap_plugin_t* p = fac->create_plugin(fac, &host, d->id);
        CHECK(p && p->init(p), "create + init (%.0f Hz)", sr);
        auto* params = (const clap_plugin_params_t*)p->get_extension(p, CLAP_EXT_PARAMS);
        auto* state = (const clap_plugin_state_t*)p->get_extension(p, CLAP_EXT_STATE);
        auto* pload = (const clap_plugin_preset_load_t*)p->get_extension(p, CLAP_EXT_PRESET_LOAD);
        CHECK(params && state && pload, "params, state, preset-load");
        if (sr == 44100.0)
        {
            CHECK(params->count(p) == 21, "21 params (20 + Preset): %u", params->count(p));
            clap_param_info_t inf; char txt[64]; double v;
            for (uint32_t i = 0; i < params->count(p); ++i)
            {
                params->get_info(p, i, &inf); params->get_value(p, inf.id, &v); params->value_to_text(p, inf.id, v, txt, sizeof txt);
                if (i < 4) std::printf("INFO    param %u '%s' [%g..%g] = %s\n", i, inf.name, inf.min_value, inf.max_value, txt);
            }
            static char buf[16][64];
            for (int k = 0; k < 16; ++k) { params->value_to_text(p, 1, k, buf[k], 64); names[k] = buf[k]; }
        }
        CHECK(p->activate(p, sr, 32, 4096), "activate");
        p->start_processing(p);
        Run run { p, params, sr };
        // a test signal: bass + mid tones with a drum-like pulse
        std::vector<float> sig((size_t)(sr * 1.5));
        double dryE = 0;
        for (size_t i = 0; i < sig.size(); ++i)
        {
            double t = i / sr, beat = std::fmod(t, 0.5);
            sig[i] = (float)(0.25 * std::sin(2 * M_PI * 55 * t) + 0.12 * std::sin(2 * M_PI * 440 * t) + 0.3 * std::exp(-beat * 40) * std::sin(2 * M_PI * 120 * t));
            dryE += sig[i] * sig[i];
        }
        double dryRms = std::sqrt(dryE / sig.size());
        bool allOk = true; double worstDb = 0;
        for (int k = 0; k < 16; ++k)
        {
            InEvents ev; ev.list = { &ev, in_size, in_get };
            addParam(ev, 2, 0); addParam(ev, 1, k); addParam(ev, 3, 100);
            run.render(sig, &ev);
            double e = 0, pk = 0; bool fin = true;
            for (size_t i = (size_t)(sr * 0.25); i < run.L.size(); ++i) { fin &= std::isfinite(run.L[i]) && std::isfinite(run.R[i]); e += run.L[i] * run.L[i]; pk = std::fmax(pk, std::fabs(run.L[i])); }
            double rmsDb = 20 * std::log10(std::sqrt(e / (run.L.size() - (size_t)(sr * 0.25))) / dryRms);
            bool ok = fin && pk < 1.5 && pk > 0.001;
            allOk &= ok; if (std::fabs(rmsDb) > std::fabs(worstDb)) worstDb = rmsDb;
            if (sr == 44100.0) std::printf("INFO    %-14s 100%%: peak %6.1f dBFS, level %+5.1f dB vs dry%s\n", names[k], 20 * std::log10(pk + 1e-12), rmsDb, ok ? "" : "  <-- BAD");
        }
        CHECK(allOk, "all 16 distortions at 100%%: finite, sane peaks (largest level change %+.1f dB)", worstDb);
        // Link chain
        InEvents ev2; ev2.list = { &ev2, in_size, in_get };
        addParam(ev2, 2, 1); addParam(ev2, 4, 40); addParam(ev2, 7, 70); addParam(ev2, 10, 25); addParam(ev2, 13, 80);
        run.render(sig, &ev2);
        bool fin = true; double pk = 0;
        for (float x : run.L) { fin &= std::isfinite(x); pk = std::fmax(pk, std::fabs(x)); }
        CHECK(fin && pk > 0.001 && pk < 1.5, "Link chain (Soft Clip, Tape, Rectify, 808 Purr) renders: peak %.1f dBFS", 20 * std::log10(pk));
        // a preset through the Preset param: the plugin reports every value back
        InEvents ev3; ev3.list = { &ev3, in_size, in_get };
        addParam(ev3, 100000, 25);   // "Chiptune Crush"
        OutEvents out; out.list = { &out, out_push };
        run.render(sig, &ev3, &out);
        double mode = -1, crush = -1;
        for (auto& kv : out.values) { if (kv.first == 2) mode = kv.second; if (kv.first == 11) crush = kv.second; }
        fin = true; pk = 0;
        for (float x : run.L) { fin &= std::isfinite(x); pk = std::fmax(pk, std::fabs(x)); }
        CHECK(out.count == 21 && mode == 1 && std::fabs(crush - 70) < 0.01 && fin && pk > 0.001 && pk < 1.0,
              "Preset param loads 'Chiptune Crush' (Link, Bitcrush %.0f%%), reports 21 values, renders (peak %.1f dBFS)", crush, 20 * std::log10(pk));
        int before = rescans;
        CHECK(pload->from_location(p, CLAP_PRESET_DISCOVERY_LOCATION_PLUGIN, nullptr, "21") && rescans == before + 1,
              "preset-load from_location('21' = PlugnB Warm Keys) + host rescan");
        double tape; params->get_value(p, 7, &tape);
        CHECK(std::fabs(tape - 40) < 0.01, "PlugnB Warm Keys: Tape %.0f%%", tape);
        // state
        Buf b; clap_ostream_t os { &b, os_write };
        CHECK(state->save(p, &os), "state save (%zu bytes)", b.d.size());
        const clap_plugin_t* q = fac->create_plugin(fac, &host, d->id);
        q->init(q);
        auto* qstate = (const clap_plugin_state_t*)q->get_extension(q, CLAP_EXT_STATE);
        auto* qparams = (const clap_plugin_params_t*)q->get_extension(q, CLAP_EXT_PARAMS);
        clap_istream_t is { &b, is_read };
        bool same = qstate->load(q, &is);
        for (uint32_t i = 0; i < 20; ++i) { double a, c; params->get_value(p, i, &a); qparams->get_value(q, i, &c); same &= std::fabs(a - c) < 1e-4; }
        double pa, pq; params->get_value(p, 100000, &pa); qparams->get_value(q, 100000, &pq);
        CHECK(same && pa == pq, "state loads into a new instance: all values and the preset match");
        q->destroy(q);
        p->stop_processing(p); p->deactivate(p); p->destroy(p);
    }
    entry->deinit();
    std::printf("%s (%d failures)\n", fails ? "RESULT: FAIL" : "RESULT: PASS", fails);
    return fails ? 1 : 0;
}
