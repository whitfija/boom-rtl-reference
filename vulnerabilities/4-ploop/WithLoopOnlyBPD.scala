// --- Loop predictor + BIM/BTB, no TAGE. Verified: loop.scala only reads the
// generic interface (f2 predicted_pc/is_br, f3 taken), so this chain is valid.
// Tests whether PLoop's root cause is the loop predictor itself, or whether
// it depends on TAGE's machinery to function.
//
// NOTE: if this lives in its own file rather than being appended to
// config-mixins.scala, make sure the file is in package boom.v3.common and
// has the same imports in scope as config-mixins.scala (Config,
// TilesLocated, InSubsystem, BoomTileAttachParams,
// BranchPredictionBankResponse, Parameters, and the *BranchPredictorBank
// classes).
class WithLoopOnlyBPD extends Config((site, here, up) => {
  case TilesLocated(InSubsystem) => up(TilesLocated(InSubsystem), site) map {
    case tp: BoomTileAttachParams => tp.copy(tileParams = tp.tileParams.copy(core = tp.tileParams.core.copy(
      bpdMaxMetaLength = 64,
      globalHistoryLength = 16,
      localHistoryLength = 1,
      localHistoryNSets = 0,
      branchPredictor = ((resp_in: BranchPredictionBankResponse, p: Parameters) => {
        val loop = Module(new LoopBranchPredictorBank()(p))
        val btb  = Module(new BTBBranchPredictorBank()(p))
        val bim  = Module(new BIMBranchPredictorBank()(p))
        val preds = Seq(loop, btb, bim)
        preds.map(_.io := DontCare)
        bim.io.resp_in(0)  := resp_in
        btb.io.resp_in(0)  := bim.io.resp
        loop.io.resp_in(0) := btb.io.resp
        (preds, loop.io.resp)
      })
    )))
    case other => other
  }
})
