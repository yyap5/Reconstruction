#include "Evaluation.hxx"

Float_t Evaluation::CalEff( //<efficiency, purity>
    const int& target_event,
    TTree* G4Track, const std::vector<std::pair<std::vector<two_vector>, std::vector<two_vector>>>& ReconTrack){

  //Read TrueTrack
  std::unordered_map<int, std::vector<three_vector>> TrueTrack;
  ReadG4Track(G4Track, target_event, TrueTrack);

  //find used Z from matched recon track
  std::unordered_set<Float_t> FiberPosZ = GetFiberPosZ();

  //TrueTrack to Fiber sheet position hits
  std::unordered_map<int, std::vector<three_vector>> TrueFiberHits = 
    GetTrueFiberHits(TrueTrack, FiberPosZ);

  return GetEfficiency(TrueFiberHits, ReconTrack);
}

std::pair<Float_t, Float_t> Evaluation::GetPrimaryEff_longest(
    const std::vector<std::pair<std::vector<two_vector>, std::vector<two_vector>>>& ReconTrack,
    const std::vector<two_vector>& PrimaryZY, const std::vector<two_vector>& PrimaryZX
    ){

  //cal length of 3Drecon track, and choose the longest one for the lepton track
  Float_t MaxLength = 0;
  int MaxLengthTrackID = -1;
  for(size_t i=0; i<ReconTrack.size(); i++){
    Float_t len = GetLen_3Dtrack(ReconTrack.at(i));
    if(MaxLength < len){
      MaxLength = len;
      MaxLengthTrackID = i;
    }
  }
  if(MaxLengthTrackID == -1){return std::make_pair(0,0);}
  std::pair<std::vector<two_vector>, std::vector<two_vector>> LongestRecon = ReconTrack.at(MaxLengthTrackID);


  //gathering the same z position hit to the unordered_map
  std::unordered_map<Float_t, std::vector<Float_t>> PrimaryZY_module; //<z position, y pos voctor>
  std::unordered_map<Float_t, std::vector<Float_t>> PrimaryZX_module;
  for(const auto& v : PrimaryZY){
    PrimaryZY_module[v.x].push_back(v.y);
  }
  for(const auto& v : PrimaryZX){
    PrimaryZX_module[v.x].push_back(v.y);
  }

  //Get true and recon z length
  int WholeZTrue = PrimaryZY_module.size() + PrimaryZX_module.size();
  int WholeZRecon = LongestRecon.first.size() + LongestRecon.second.size();

  //Cal the number of hit selected correctly
  int CorrSelect = 0;
  for(const auto& [z,y_vec] : PrimaryZY_module){
    bool corr = false;
    for(const auto& y : y_vec){
      for(const auto& recon : LongestRecon.first){
        if(std::fabs(z - recon.x) > 5.){continue;}
        if(std::fabs(y - recon.y) > 2.){continue;}
        corr = true;
      }
    }
    if(corr==true){CorrSelect++;}
  }
  for(const auto& [z,y_vec] : PrimaryZX_module){
    bool corr = false;
    for(const auto& y : y_vec){
      for(const auto& recon : LongestRecon.second){
        if(std::fabs(z - recon.x) > 5.){continue;}
        if(std::fabs(y - recon.y) > 2.){continue;}
        corr = true;
      }
    }
    if(corr==true){CorrSelect++;}
  }

  Float_t eff = static_cast<Float_t>(CorrSelect) / WholeZTrue;
  Float_t pur = static_cast<Float_t>(CorrSelect) / WholeZRecon;

  return std::make_pair(eff, pur);

}

std::pair<Float_t, Float_t> Evaluation::CalPrimaryEff( //<efficiency, purity>
    const int& target_event,
    TTree* G4Track, const std::vector<std::pair<std::vector<two_vector>, std::vector<two_vector>>>& ReconTrack){

  //Read TrueTrack
  std::unordered_map<int, std::vector<three_vector>> TrueTrack;
  ReadG4Track(G4Track, target_event, TrueTrack);

  //find used Z from matched recon track
  std::unordered_set<Float_t> FiberPosZ = GetFiberPosZ();

  //TrueTrack to Fiber sheet position hits
  std::unordered_map<int, std::vector<three_vector>> TrueFiberHits = 
    GetTrueFiberHits(TrueTrack, FiberPosZ);

  return GetPrimaryTrackEfficiency(TrueFiberHits, ReconTrack);
}

//for kalmanfilter
Float_t Evaluation::CalEff( //<efficiency, purity>
    const int& target_event,
    TTree* G4Track, const std::unordered_map<int, std::vector<three_vector>>& ReconTrack,
    Float_t shift_x, Float_t shift_y, Float_t shift_z){

  //Read TrueTrack
  std::unordered_map<int, std::vector<three_vector>> TrueTrack;
  ReadG4Track(G4Track, target_event, TrueTrack);

  //Shift TrueTrack for kalman filter coordinate
  std::unordered_map<int, std::vector<three_vector>> ShiftedTrueTrack = ShiftTrack(TrueTrack, shift_x, shift_y, shift_z);

  //debug
  /*
     std::cout << "True Track" << std::endl;
     for(const auto& [key,track] : ShiftedTrueTrack){
     std::cout << "----------key : " << key << std::endl;
     for(const auto& hit : track){
     std::cout << "(" << hit.x << ", " << hit.y << ", " << hit.z << ")" << std::endl;
     }
     }
     for(const auto& pair_track : ReconTrack){
     std::cout << "zy track---------------" << std::endl;
     for(const auto& zy_track : pair_track.first){
     std::cout << "(" << zy_track.x << ", " << zy_track.y << ")" << std::endl; }
     std::cout << "zx track---------------" << std::endl;
     for(const auto& zx_track : pair_track.second){
     std::cout << "(" << zx_track.x << ", " << zx_track.y << ")" << std::endl;
     }
     }
   */
  //debug

  //find used Z from matched recon track
  std::unordered_set<Float_t> FiberPosZ = GetFiberPosZ_kalman(shift_z);

  //TrueTrack to Fiber sheet position hits
  std::unordered_map<int, std::vector<three_vector>> TrueFiberHits = 
    GetTrueFiberHits(ShiftedTrueTrack, FiberPosZ);

  return GetEfficiency_3D(TrueFiberHits, ReconTrack);
}

void Evaluation::ReadG4Track( //Read True G4 Track
    TTree* G4Track,
    const Int_t& target_event,
    std::unordered_map<int, std::vector<three_vector>>& TrueTrack //<trackID, track points vector>
    ){

  Int_t file;
  Int_t event;
  Int_t trackID; //trackID = 1 ---> primary track
  Int_t parentID;
  Float_t P;
  three_vector pos;

  G4Track->SetBranchAddress("file", &file);
  G4Track->SetBranchAddress("event", &event);
  G4Track->SetBranchAddress("trackID", &trackID);
  G4Track->SetBranchAddress("parentID", &parentID);
  G4Track->SetBranchAddress("P", &P);
  G4Track->SetBranchAddress("pos", &pos);

  for(int i=0; i<G4Track->GetEntries(); i++){
    G4Track->GetEntry(i);
    if(event != target_event){continue;}
    TrueTrack[trackID].push_back(pos);
  }

}

std::unordered_set<Float_t> Evaluation::GetFiberPosZ(
    const std::vector<std::pair<std::vector<two_vector>, std::vector<two_vector>>>& ReconTrack){

  std::unordered_set<Float_t> used_z;

  for(const auto& track : ReconTrack){
    for(const auto& v : track.first){used_z.insert(v.x);}
    for(const auto& v : track.second){used_z.insert(v.x);}
  }

  return used_z;
}

//for normal coordinate
std::unordered_set<Float_t> Evaluation::GetFiberPosZ(){
  std::unordered_set<Float_t> FiberLayer;
  for(Float_t fiber_z=-900.75; fiber_z<1000; fiber_z+=10){
    FiberLayer.insert(fiber_z);
  }
  return FiberLayer;
}

//for kalman coordinate
std::unordered_set<Float_t> Evaluation::GetFiberPosZ_kalman(Float_t shift_z){
  std::unordered_set<Float_t> FiberLayer;
  for(Float_t fiber_z=-900.75; fiber_z<1000; fiber_z+=10){
    FiberLayer.insert(ShiftZ(fiber_z, shift_z));
  }
  return FiberLayer;
}


std::unordered_map<int, std::vector<three_vector>> Evaluation::GetTrueFiberHits(
    std::unordered_map<int, std::vector<three_vector>>& TrueTrack, std::unordered_set<Float_t>& FiberPosZ){

  std::unordered_map<int, std::vector<three_vector>> TrueFiberHits;

  for(const auto& [key, truetrack] : TrueTrack){
    for(const auto& fiberhit : FiberPosZ){
      if(fiberhit < GetMin_threevZ(truetrack) or GetMax_threevZ(truetrack) < fiberhit){continue;}
      TrueFiberHits[key].push_back(ConvertToFiberHit(fiberhit, truetrack));
    }
  }
  return TrueFiberHits;
}

std::unordered_map<int, std::vector<three_vector>> Evaluation::GetTruePrimaryFiberHits(
    std::unordered_map<int, std::vector<three_vector>>& TrueTrack, std::unordered_set<Float_t>& FiberPosZ){

  std::unordered_map<int, std::vector<three_vector>> TrueFiberHits;

  for(const auto& [key, truetrack] : TrueTrack){
    if(key != 1){continue;}
    for(const auto& fiberhit : FiberPosZ){
      if(fiberhit < GetMin_threevZ(truetrack) or GetMax_threevZ(truetrack) < fiberhit){continue;}
      TrueFiberHits[key].push_back(ConvertToFiberHit(fiberhit, truetrack));
    }
  }
  return TrueFiberHits;
}

three_vector Evaluation::ConvertToFiberHit(
    const Float_t& fiberhit, const std::vector<three_vector>& truetrack){

  three_vector min_hit;
  three_vector max_hit;
  //min
  Float_t Value = 100000;
  for(const auto& v : truetrack){
    if(v.z > fiberhit){continue;}
    if(std::fabs(v.z - fiberhit) < Value){
      min_hit = v;
      Value = std::fabs(v.z - fiberhit);
    }
  }
  //max
  Value = 100000;
  for(const auto& v : truetrack){
    if(v.z < fiberhit){continue;}
    if(std::fabs(v.z - fiberhit) < Value){
      max_hit = v;
      Value = std::fabs(v.z - fiberhit);
    }
  }
  Float_t x = min_hit.x + (max_hit.x - min_hit.x) * (fiberhit - min_hit.z) / (max_hit.z - min_hit.z);
  Float_t y = min_hit.y + (max_hit.y - min_hit.y) * (fiberhit - min_hit.z) / (max_hit.z - min_hit.z);
  Float_t z = fiberhit;

  return three_vector{x, y, z};
}

Float_t Evaluation::GetEfficiency(
    const std::unordered_map<int, std::vector<three_vector>>& TrueFiberHits,
    const std::vector<std::pair<std::vector<two_vector>, std::vector<two_vector>>>& ReconTrack){

  int true_track_num = 0;
  int recon_track_num = 0;

  for(const auto& [key, true_vec] : TrueFiberHits){
    if(true_vec.size() < fThresholdHitNum){continue;}//if #hit < 4, they are not regarded as ture track
    true_track_num++;
    //one true track hits num
    int true_num = static_cast<int>(true_vec.size());
    //cal the number of the reconstructed hits
    for(const auto& recon_pair_track : ReconTrack){
      int recon_hit_num = 0;
      for(const auto& true_hit : true_vec){
        for(const auto& zy_hit : recon_pair_track.first){
          if(GetLen_twov(two_vector{true_hit.z, true_hit.y}, zy_hit) < 1.){recon_hit_num++;}
        }
        for(const auto& zx_hit : recon_pair_track.second){
          if(GetLen_twov(two_vector{true_hit.z, true_hit.x}, zx_hit) < 1.){recon_hit_num++;}
        }
      }
      if((static_cast<Float_t>(recon_hit_num) / true_num) > fReconThresholdRatio){recon_track_num++;break;}
    }
  }

  return static_cast<Float_t>(recon_track_num) / true_track_num;
}

std::pair<Float_t, Float_t> Evaluation::GetPrimaryTrackEfficiency(
    //<efficiency, purity>
    const std::unordered_map<int, std::vector<three_vector>>& TrueFiberHits,
    const std::vector<std::pair<std::vector<two_vector>, std::vector<two_vector>>>& ReconTrack){

  std::vector<three_vector> PrimaryTrack = TrueFiberHits.at(1);

  if(PrimaryTrack.size() < fThresholdHitNum){
    return std::make_pair(-1,-1);
  }

  int true_track_num = 0;
  std::unordered_map<int, int> EfficiencyMap;
  //initialize
  for(size_t i=0; i<ReconTrack.size(); i++){
    EfficiencyMap[static_cast<int>(i)] = 0;
  }

  for(const auto& primary_hit : PrimaryTrack){
    true_track_num++;
    for(size_t i=0; i<ReconTrack.size(); i++){
      for(const auto& zy_hit : ReconTrack.at(i).first){
        if(GetLen_twov(two_vector{primary_hit.z, primary_hit.y}, zy_hit) < 1.){
          EfficiencyMap[static_cast<int>(i)]++;
        }
      }
      for(const auto& zx_hit : ReconTrack.at(i).second){
        if(GetLen_twov(two_vector{primary_hit.z, primary_hit.x}, zx_hit) < 1.){
          EfficiencyMap[static_cast<int>(i)]++;
        }
      }
    }
  }
  //GetMaximumu efficiency track
  Float_t max_eff = -1;
  int trackID_primary = -1;
  for(const auto& [key, eff] : EfficiencyMap){
    if(max_eff < eff){
      max_eff = eff;
      trackID_primary = key;
    }
  }
  if(trackID_primary == -1){return std::make_pair(-1,-1);}
  Float_t efficiency = static_cast<Float_t>(EfficiencyMap.at(trackID_primary)) / true_track_num;
  //cal purity
  int whole_track = 0;
  for(const auto& zy_hit : ReconTrack.at(trackID_primary).first){
    whole_track++;
  }
  for(const auto& zx_hit : ReconTrack.at(trackID_primary).second){
    whole_track++;
  }
  Float_t purity = static_cast<Float_t>(EfficiencyMap.at(trackID_primary)) / whole_track;

  return std::make_pair(efficiency, purity);


}

Float_t Evaluation::GetEfficiency_3D(
    const std::unordered_map<int, std::vector<three_vector>>& TrueFiberHits,
    const std::unordered_map<int, std::vector<three_vector>>& ReconTrack){

  //parameter
  Float_t judge_len = 10.;

  int true_track_num = 0;
  int recon_track_num = 0;

  for(const auto& [key, true_vec] : TrueFiberHits){
    if(true_vec.size() < fThresholdHitNum){continue;}//if #hit < 4, they are not regarded as true track
    true_track_num++;
    //one true track hits num
    int true_num = static_cast<int>(true_vec.size());
    for(const auto& [key,recon_track] : ReconTrack){
      int recon_hit_num = 0;
      for(const auto& true_hit : true_vec){
        for(const auto& recon_hit : recon_track){
          if(GetLen_threev(true_hit, recon_hit) < judge_len){recon_hit_num++;}
        }
      }
      if((static_cast<Float_t>(recon_hit_num) / true_num) > fReconThresholdRatio){recon_track_num++;break;}
    }
  }
  return static_cast<Float_t>(recon_track_num) / true_track_num;
}

Float_t Evaluation::GetLen_twov(const two_vector& one, const two_vector& two){
  return std::sqrt((one.x - two.x)*(one.x - two.x) + (one.y - two.y)*(one.y - two.y));
}

Float_t Evaluation::GetLen_threev(const three_vector& one, const three_vector& two){
  return std::sqrt(
      (one.x - two.x) * (one.x - two.x) +
      (one.y - two.y) * (one.y - two.y) +
      (one.z - two.z) * (one.z - two.z));
}

Float_t Evaluation::GetLen_3Dtrack(const std::pair<std::vector<two_vector>, std::vector<two_vector>>& recontrack){

  std::pair<std::vector<two_vector>, std::vector<two_vector>> ReconTrack = recontrack;

  InsertZ(ReconTrack);

  Float_t Length = 0;
  for(size_t i=0; i<(ReconTrack.first.size()-1); i++){
    std::vector<two_vector> first_v;
    first_v.push_back(ReconTrack.first.at(i));
    first_v.push_back(ReconTrack.first.at(i+1));
    std::vector<two_vector> second_v;
    second_v.push_back(ReconTrack.second.at(i));
    second_v.push_back(ReconTrack.second.at(i+1));

    Length += GetLen_3Dtrack_seg(std::make_pair(first_v, second_v));

  }

  return Length;
}

Float_t Evaluation::GetLen_3Dtrack_seg(const std::pair<std::vector<two_vector>, std::vector<two_vector>>& seg_track){
  Float_t z = std::fabs(seg_track.first.at(0).x - seg_track.first.at(1).x);
  Float_t x = std::fabs(seg_track.first.at(0).y - seg_track.first.at(1).y);
  Float_t y = std::fabs(seg_track.second.at(0).y - seg_track.second.at(1).y);
  return std::sqrt(x*x + y*y + z*z);
}

void Evaluation::InsertZ(std::pair<std::vector<two_vector>, std::vector<two_vector>>& Track){

  for(const auto& first_track : Track.first){
    bool exist_sign = false;
    two_vector less_hit = two_vector{-10000000, 0};
    two_vector more_hit = two_vector{10000000, 0};
    for(const auto& second_track : Track.second){
      if(first_track.x == second_track.x){exist_sign=true;break;}
      if(less_hit.x < second_track.x and second_track.x < first_track.x){less_hit = second_track;}
      if(second_track.x < more_hit.x and first_track.x < second_track.x){more_hit = second_track;}
    }
    if(exist_sign==false){
      Track.second.push_back(two_vector{first_track.x, (less_hit.y+more_hit.y)/2.f});
    }
  }

  for(const auto& first_track : Track.second){
    bool exist_sign = false;
    two_vector less_hit = two_vector{-10000000, 0};
    two_vector more_hit = two_vector{10000000, 0};
    for(const auto& second_track : Track.first){
      if(first_track.x == second_track.x){exist_sign=true;break;}
      if(less_hit.x < second_track.x and second_track.x < first_track.x){less_hit = second_track;}
      if(second_track.x < more_hit.x and first_track.x < second_track.x){more_hit = second_track;}
    }
    if(exist_sign==false){
      Track.first.push_back(two_vector{first_track.x, (less_hit.y+more_hit.y)/2.f});
    }
  }

  //srot
  std::sort(Track.first.begin(), Track.first.end(),
      [](const two_vector& a, const two_vector& b){
      return a.x < b.x;
      });
  std::sort(Track.second.begin(), Track.second.end(),
      [](const two_vector& a, const two_vector& b){
      return a.x < b.x;
      });

}

Float_t Evaluation::GetMin_threevZ(const std::vector<three_vector>& v){
  Float_t Min = 1000000;
  for(const auto& hit : v){
    if(hit.z < Min){Min = hit.z;}
  }
  return Min;
}

Float_t Evaluation::GetMax_threevZ(const std::vector<three_vector>& v){
  Float_t Max = -1000000;
  for(const auto& hit : v){
    if(hit.z > Max){Max = hit.z;}
  }
  return Max;
}

void Evaluation::SetReconThresholdRatio(Float_t value){
  fReconThresholdRatio = value;
}

void Evaluation::SetThresholdHitNum(Float_t value){
  fThresholdHitNum = value;
}

std::unordered_map<int, std::vector<three_vector>> Evaluation::ShiftTrack(
    const std::unordered_map<int, std::vector<three_vector>>& TrueTrack,
    Float_t shift_x, Float_t shift_y, Float_t shift_z){

  std::unordered_map<int, std::vector<three_vector>> ShiftedTrack;
  for(const auto& [key, track] : TrueTrack){
    for(const auto& hit : track){
      ShiftedTrack[key].push_back(three_vector{
          ShiftX(hit.x, shift_x), 
          ShiftY(hit.y, shift_y), 
          ShiftZ(hit.z, shift_z)});
    }
  }
  return ShiftedTrack;
}

Float_t Evaluation::ShiftX(Float_t x, Float_t shift){
  return x -150*shift;
}

Float_t Evaluation::ShiftY(Float_t y, Float_t shift){
  return y -150*shift;
}

Float_t Evaluation::ShiftZ(Float_t z, Float_t shift){
  return z + 0.5 - 5.*shift;
}

std::vector<two_vector> Evaluation::GetG4ZY(const int& target_event, TTree* G4Track,
    Float_t ShiftX, Float_t ShiftY, Float_t ShiftZ){
  std::vector<two_vector> G4ZY;
  //Read TrueTrack
  std::unordered_map<int, std::vector<three_vector>> TrueTrack;
  ReadG4Track(G4Track, target_event, TrueTrack);
  std::unordered_map<int, std::vector<three_vector>> ShiftedTrueTrack = ShiftTrack(TrueTrack, ShiftX, ShiftY, ShiftZ);

  for(const auto& [key,track] : ShiftedTrueTrack){
    for(const auto& hit : track){
      G4ZY.push_back(two_vector{hit.z, hit.y});
    }
  }
  return G4ZY;
}

std::vector<two_vector> Evaluation::GetG4ZX(const int& target_event, TTree* G4Track,
    Float_t ShiftX, Float_t ShiftY, Float_t ShiftZ){
  std::vector<two_vector> G4ZX;
  //Read TrueTrack
  std::unordered_map<int, std::vector<three_vector>> TrueTrack;
  ReadG4Track(G4Track, target_event, TrueTrack);
  std::unordered_map<int, std::vector<three_vector>> ShiftedTrueTrack = ShiftTrack(TrueTrack, ShiftX, ShiftY, ShiftZ);

  for(const auto& [key,track] : ShiftedTrueTrack){
    for(const auto& hit : track){
      G4ZX.push_back(two_vector{hit.z, hit.x});
    }
  }
  return G4ZX;
}

std::unordered_map<int, std::vector<three_vector>> Evaluation::GetG4(const int& target_event,
    TTree* G4Track, Float_t shift_x, Float_t shift_y, Float_t shift_z){

  std::unordered_map<int, std::vector<three_vector>> TrueTrack;
  ReadG4Track(G4Track, target_event, TrueTrack);
  std::unordered_map<int, std::vector<three_vector>> ShiftedTrueTrack = ShiftTrack(TrueTrack, shift_x, shift_y, shift_z);

  return ShiftedTrueTrack;
}



