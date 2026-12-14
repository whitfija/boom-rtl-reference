// --- NLP-only: BIM + BTB, no TAGE, no Loop.
// Matches Chavda's "wrote a config encompassing the BTB and BIM" (thesis §5.2.1).
// Expected: BRAD-v1 succeeds, PINK succeeds, PLoop fails (no loop), BRAD-v2 N/A (no TAGE).
//
// NOTE: if this lives in its own file rather than being appended to
// config-mixins.scala, make sure the file is in package boom.v3.common and
// has the same imports in scope as config-mixins.scala (Config,
// TilesLocated, InSubsystem, BoomTileAttachParams,
// BranchPredictionBankResponse, Parameters, and the *BranchPredictorBank
// classes).
class WithNLPOnlyBPD extends Config((site, here, up) => {
  case TilesLocated(InSubsystem) => up(TilesLocated(InSubsystem), site) map {
    case tp: BoomTileAttachParams => tp.copy(tileParams = tp.tileParams.copy(core = tp.tileParams.core.copy(
      bpdMaxMetaLength = 45,
      globalHistoryLength = 16,
      localHistoryLength = 1,
      localHistoryNSets = 0,
      branchPredictor = ((resp_in: BranchPredictionBankResponse, p: Parameters) => {
        val btb = Module(new BTBBranchPredictorBank()(p))
        val bim = Module(new BIMBranchPredictorBank()(p))
        val preds = Seq(bim, btb)
        preds.map(_.io := DontCare)
        bim.io.resp_in(0) := resp_in
        btb.io.resp_in(0) := bim.io.resp
        (preds, btb.io.resp)
      })
    )))
    case other => other
  }
})
