// --- TAGE enabled, Loop predictor removed (WithTAGELBPD's chain minus `loop`).
// Expected: BRAD-v2 succeeds (needs more training rounds than NLP), PLoop fails,
// BRAD-v1 fails (TAGE overrides BIM), PINK succeeds.
//
// NOTE: if this lives in its own file rather than being appended to
// config-mixins.scala, make sure the file is in package boom.v3.common and
// has the same imports in scope as config-mixins.scala (Config,
// TilesLocated, InSubsystem, BoomTileAttachParams,
// BranchPredictionBankResponse, Parameters, and the *BranchPredictorBank
// classes).
class WithTAGENoLoopBPD extends Config((site, here, up) => {
  case TilesLocated(InSubsystem) => up(TilesLocated(InSubsystem), site) map {
    case tp: BoomTileAttachParams => tp.copy(tileParams = tp.tileParams.copy(core = tp.tileParams.core.copy(
      bpdMaxMetaLength = 120,
      globalHistoryLength = 64,
      localHistoryLength = 1,
      localHistoryNSets = 0,
      branchPredictor = ((resp_in: BranchPredictionBankResponse, p: Parameters) => {
        val tage = Module(new TageBranchPredictorBank()(p))
        val btb  = Module(new BTBBranchPredictorBank()(p))
        val bim  = Module(new BIMBranchPredictorBank()(p))
        val ubtb = Module(new FAMicroBTBBranchPredictorBank()(p))
        val preds = Seq(tage, btb, ubtb, bim)
        preds.map(_.io := DontCare)
        ubtb.io.resp_in(0) := resp_in
        bim.io.resp_in(0)  := ubtb.io.resp
        btb.io.resp_in(0)  := bim.io.resp
        tage.io.resp_in(0) := btb.io.resp
        (preds, tage.io.resp)
      })
    )))
    case other => other
  }
})
