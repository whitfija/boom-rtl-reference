// Add these three to BoomConfigs.scala, next to SmallBoomV3PMUConfig,
// following the same idiom:
//   SmallBoomV3PMUConfig extends Config(new boom.v3.common.WithTilePMU() ++ new SmallBoomV3Config)

class SmallBoomV3NLPOnlyConfig extends Config(
  new boom.v3.common.WithNLPOnlyBPD ++
  new SmallBoomV3Config)

class SmallBoomV3TAGENoLoopConfig extends Config(
  new boom.v3.common.WithTAGENoLoopBPD ++
  new SmallBoomV3Config)

class SmallBoomV3LoopOnlyConfig extends Config(
  new boom.v3.common.WithLoopOnlyBPD ++
  new SmallBoomV3Config)

// PINK needs no new config — test against plain SmallBoomV3Config.
