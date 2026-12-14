#include <TFile.h>
#include <TTree.h>
#include <TString.h>
#include <TApplication.h>

#include "DataTypes.hxx"
#include "TrackReconstructor.hxx"
#include "HitMerger.hxx"
#include "HITSTreeReader.hxx"
#include "Plotter.hxx"
#include "Sort.hxx"
#include "Recon3D.hxx"
#include "ParameterMessenger.hxx"
#include "Evaluation.hxx"
#include "ChargeID.hxx"


int main(int argc, char* argv[]){
  ////////////////////////////
  //Prepare output root file//
  ////////////////////////////
  TFile *outfile = new TFile("~/yasushi/SWDsoftware/ReconstructionOutput/temp.root", "recreate");
  TTree *outtree = new TTree("CIDtree", "charge identification information");
  Int_t _filenumber;
  Int_t _eventnumber;
  Float_t _CIDmean;
  Float_t _CIDwin;
  four_momentum _primaryInitialMomentum;
  outtree->Branch("filenumber", &_filenumber);
  outtree->Branch("eventnumber", &_eventnumber);
  outtree->Branch("CIDmean", &_CIDmean);
  outtree->Branch("CIDwin", &_CIDwin);
  outtree->Branch("primaryInitialMomentum", &_primaryInitialMomentum, "px/F:py/F:pz/F:E/F");
  for(int target_file=0; target_file<50; target_file++){
    //if(target_file!=19){continue;}
    _filenumber = target_file;
    std::cout  << "file : " << target_file << std::endl;



    //////////////////
    //Open ROOT File//
    //////////////////
    TFile* _file0 = TFile::Open(Form("/home/daiki/yasushi/nd280/mc/Pgun/monoE/mu-500-pgun/gun_mu-_500MeV_%04d_tree.root", target_file));
    //TFile* _file0 = TFile::Open(Form("/home/daiki/yasushi/nd280/mc/Pgun/monoE-stagv2-06mm/e-500-pgun-MultiRead-CH4/gun_e-_500MeV_%04d_tree.root", target_file));
    TTree* tree = (TTree*)_file0->Get("swdhits");
    int max_event_num = tree->GetMaximum("event");

    for(int target_event=0; target_event<=max_event_num; target_event++){
      //if(target_event!=4){continue;}
      _eventnumber = target_event;

      HitMerger hit_merger;
      Sort sort_hits;
      TrackReconstructor track_reconstructor;
      Recon3D track_reconstructor3D;
      Plotter plotevent;
      Evaluation evaluation;
      ChargeID chargeID;
      ParameterMessenger messenger;
      //Read Macro file
      if(argc == 2){
        std::string MacroFileName = Form("../Settings/%s", argv[1]);
        messenger.LoadFile(MacroFileName, track_reconstructor, track_reconstructor3D, evaluation);
      }

      //////////////////////
      //Read hits and save//
      //////////////////////
      HITSTreeReader SWDhits(tree, target_event);

      _primaryInitialMomentum = SWDhits.GetPrimaryInitialMomentum();

      std::unordered_map<int,std::vector<std::pair<Int_t,charge_two_vector>>> hits_by_module_ZY = SWDhits.GetAllHitsZY();
      std::unordered_map<int,std::vector<std::pair<Int_t,charge_two_vector>>> hits_by_module_ZX = SWDhits.GetAllHitsZX();

      //////////////
      //Merge Hits//
      //////////////
      std::unordered_map<int, std::vector<std::pair<int, two_vector>>> merged_hits_by_module_ZY;
      std::unordered_map<int, std::vector<std::pair<int, two_vector>>> merged_hits_by_module_ZX;
      for(const auto& [key, cp] : hits_by_module_ZY){
        merged_hits_by_module_ZY[key] = hit_merger.Merge(cp);
      }
      for(const auto& [key, cp] : hits_by_module_ZX){
        merged_hits_by_module_ZX[key] = hit_merger.Merge(cp);
      }

      /////////////
      //Sort hits//
      /////////////
      std::vector<std::vector<std::pair<int, two_vector>>> sorted_hits_ZY = sort_hits.ForwardSort(merged_hits_by_module_ZY);
      std::vector<std::vector<std::pair<int, two_vector>>> sorted_hits_ZX = sort_hits.ForwardSort(merged_hits_by_module_ZX);

      //////////////////
      //Reconstruction//
      //////////////////
      std::unordered_map<int, std::vector<std::pair<int, two_vector>>> recon_track_ZY = track_reconstructor.Reconstruct(sorted_hits_ZY);
      std::unordered_map<int, std::vector<std::pair<int, two_vector>>> recon_track_ZX = track_reconstructor.Reconstruct(sorted_hits_ZX);

      /////////////////////
      //3D Reconstruction//
      /////////////////////
      std::vector<std::pair<std::vector<two_vector>, std::vector<two_vector>>> matched_track = track_reconstructor3D.Recon(recon_track_ZX, recon_track_ZY);

      ///////
      //CID//
      ///////
      std::vector<three_vector> LongestTrack = chargeID.GetLongestTrack(matched_track);
      _CIDmean = chargeID.GetChargeID(0, SWDhits.GetPrimaryInitialMomentum().pz, LongestTrack);
      _CIDwin = chargeID.GetChargeID(1, SWDhits.GetPrimaryInitialMomentum().pz, LongestTrack);

      outtree->Fill();

    }
    _file0->Close();
  }
  outfile->cd();
  outtree->Write();
  outfile->Close();



  return 0;

}
